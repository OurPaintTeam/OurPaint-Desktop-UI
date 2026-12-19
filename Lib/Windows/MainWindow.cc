#include "MainWindow.h"
#include "WindowPlatform.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Actions/ActionSystem.h"
#include "../Diagnostics/ApplicationLogger.h"
#include "../Localization/TranslationManager.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/EditorPage.h"
#include "../Pages/StartPage.h"
#include "../Widgets/NotificationToast.h"

#include <QCloseEvent>
#include <QFile>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QOpenGLWindow>
#include <QStandardPaths>
#include <QMoveEvent>
#include <QResizeEvent>
#include <QScreen>
#include <QWindow>

#ifdef OURPAINT_WASM
#include <QUuid>
#endif

#include <utility>

namespace {
    constexpr qint32 EDITOR_FIRST_FRAME_TIMEOUT_MS = 3000;
    constexpr qint32 EDITOR_REVEAL_RETRY_INTERVAL_MS = 50;
}

UI::MainWindow::MainWindow(QWidget *parent)
    : BaseWindow(WidgetName::MainWindow, TextId::ApplicationName, parent),
      actions_(new ActionSystem(this, this)), startPage_(new StartPage(*actions_, this)),
      editorPage_(new EditorPage(*actions_, this)) {
    addPage(startPage_);
    addPage(editorPage_);
    connect(this, &BaseWindow::projectFileDropped, this, [this](const QString& path) {
#ifdef OURPAINT_WASM
        QFile droppedFile(path);
        if (!droppedFile.open(QIODevice::ReadOnly)) {
            ApplicationLogger::write(LogLevel::Warning, LogCategory::Documents, this,
                                     QStringLiteral("Could not read the dropped project file."));
            return;
        }
        const QByteArray contents = droppedFile.readAll();
        if (droppedFile.error() != QFile::NoError) {
            ApplicationLogger::write(LogLevel::Warning, LogCategory::Documents, this,
                                     QStringLiteral("Could not read the dropped project file."));
            return;
        }
        const QString temporaryPath = createTemporaryFileCopy(QFileInfo(path).fileName(), contents);
        if (temporaryPath.isEmpty()) {
            return;
        }
        dispatchAction({ActionId::OpenDocumentFile, temporaryPath});
#else
        dispatchAction({ActionId::OpenDocumentFile, path});
#endif
    });
    connect(actions_, &ActionSystem::actionRequested, this, &MainWindow::routeAction);
    connect(editorPage_, &EditorPage::activeDocumentChanged, this, &MainWindow::activeDocumentChanged);
    connect(editorPage_, &EditorPage::recentFilesHovered, this, &MainWindow::recentFilesHovered);
    connect(editorPage_, &EditorPage::documentTabsEmpty, this, &MainWindow::showStartPage);
    editorRevealTimeout_.setSingleShot(true);
    connect(&editorRevealTimeout_, &QTimer::timeout, this, [this]() {
        if (!editorRevealPending_) {
            return;
        }
        if (!isPageCurrent(editorPage_)) {
            editorRevealTimeout_.start(EDITOR_REVEAL_RETRY_INTERVAL_MS);
            return;
        }
        revealEditorPage();
    });
}

void UI::MainWindow::dispatchAction(ActionRequest request) {
    actions_->dispatch(std::move(request));
}

void UI::MainWindow::routeAction(const ActionRequest& request) {
    if (isPageCurrent(editorPage_)) {
        if (editorPage_->handleLocalAction(request)) {
            return;
        }
    } else if (request.id == ActionId::ActivateSketchAction || request.id == ActionId::SaveDocument ||
               request.id == ActionId::Undo || request.id == ActionId::Redo ||
               isExportAction(request.id)) {
        return;
    }
    const bool project = request.id == ActionId::OpenDocumentFile;
    if ((!project && request.id != ActionId::OpenScriptFile) ||
        !std::holds_alternative<std::monostate>(request.payload)) {
        emit actionRequested(request);
        return;
    }
#ifdef OURPAINT_WASM
    const auto filter = project ? TextId::ProjectFileFilter : TextId::ScriptFileFilter;
    QFileDialog::getOpenFileContent(
        TranslationManager::translatedText(filter),
        [this, request](const QString& fileName, const QByteArray& contents) {
            if (fileName.isEmpty()) {
                return;
            }
            const QString filePath = createTemporaryFileCopy(QFileInfo(fileName).fileName(), contents);
            if (filePath.isEmpty()) {
                return;
            }
            emit actionRequested({request.id, filePath});
        },
        this);
#else
    QString directory = project ? projectsDirectory_ : scriptsDirectory_;
    if (directory.isEmpty() || !QDir(directory).exists()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (directory.isEmpty() || !QDir(directory).exists()) {
            directory = QDir::homePath();
        }
    }
    const auto title = project ? TextId::OpenProjectTitle : TextId::OpenScriptTitle;
    const auto filter = project ? TextId::ProjectFileFilter : TextId::ScriptFileFilter;
    const QString selectedPath = QFileDialog::getOpenFileName(
        this, TranslationManager::translatedText(title), directory,
        TranslationManager::translatedText(filter));
    if (!selectedPath.isEmpty()) {
        emit actionRequested({request.id, selectedPath});
    }
#endif
}
#ifdef OURPAINT_WASM
QString UI::MainWindow::createTemporaryFileCopy(const QString& fileName,
                                               const QByteArray& contents) {
    if (!importedFilesDirectory_.isValid() || fileName.isEmpty() ||
        fileName == QStringLiteral(".") || fileName == QStringLiteral("..") ||
        fileName.contains(QChar::Null) || fileName.contains(QLatin1Char('/')) ||
        fileName.contains(QLatin1Char('\\'))) {
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this,
                                 QStringLiteral("Could not prepare the selected file."));
        return {};
    }

    const QString fileDirectory = QDir(importedFilesDirectory_.path())
        .filePath(QUuid::createUuid().toString(QUuid::WithoutBraces));
    if (!QDir().mkpath(fileDirectory)) {
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this,
                                 QStringLiteral("Could not prepare the selected file."));
        return {};
    }

    const QString filePath = QDir(fileDirectory).filePath(fileName);
    QFile fileCopy(filePath);
    if (!fileCopy.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this,
                                 QStringLiteral("Could not store the selected file."));
        return {};
    }
    if (fileCopy.write(contents) != contents.size() || !fileCopy.flush()) {
        fileCopy.close();
        QFile::remove(filePath);
        ApplicationLogger::write(LogLevel::Warning, LogCategory::General, this,
                                 QStringLiteral("Could not store the selected file."));
        return {};
    }

    fileCopy.close();
    return filePath;
}
#endif

void UI::MainWindow::showStartPage() {
    if (editorPageTransitionPending_ && editorPage_->graphicsEffect()) {
        editorPage_->setGraphicsEffect(nullptr);
    }
    editorPage_->setRenderVisible(true);
    editorRevealPending_ = false;
    editorPageTransitionPending_ = false;
    editorWindowRevealPending_ = false;
    editorRevealTimeout_.stop();
    if (!notificationPresentationReady_) {
        notificationPresentationReady_ = true;
        emit notificationPresentationReady();
    }
    setCurrentPage(startPage_);
    emit startPageShown();
    present();
}

void UI::MainWindow::showEditorPage() {
    presentEditorPage();
}

bool UI::MainWindow::activateDocumentTab(const DocumentID documentId) {
    if (!editorPage_->activateDocumentTab(documentId)) {
        return false;
    }
    presentEditorPage();
    return true;
}

void UI::MainWindow::setStartPageDocuments(const QVector<DocumentFileInfo>& documents) {
    startPage_->setDocuments(documents);
}

void UI::MainWindow::setRecentFiles(const QStringList& fullPaths) {
    editorPage_->setRecentFiles(fullPaths);
}

void UI::MainWindow::renameStartPageDocument(const QString& path, const QString& newName) {
    startPage_->renameDocument(path, newName);
}

void UI::MainWindow::showDocument(const DocumentInfo& document) {
    editorPage_->openDocument(document);
    presentEditorPage();
}

void UI::MainWindow::createDocumentTab(const DocumentInfo& document) {
    editorPage_->createDocumentTab(document);
    presentEditorPage();
}

void UI::MainWindow::updateDocumentTabInfo(const DocumentInfo& document) {
    editorPage_->updateDocumentTabInfo(document);
}

void UI::MainWindow::renameDocumentTab(const DocumentID documentId, const QString& newName) {
    editorPage_->renameDocumentTab(documentId, newName);
}

void UI::MainWindow::closeDocumentTab(const DocumentID documentId) {
    editorPage_->closeDocumentTab(documentId);
}

void UI::MainWindow::setConstraintButtonsVisible(const QVector<ConstraintType>& constraints,
                                                 const bool visible) {
    editorPage_->setConstraintButtonsVisible(constraints, visible);
}

void UI::MainWindow::setToolButtonsHighlighted(const QVector<SketchAction>& actions,
                                              const bool highlighted) {
    editorPage_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::MainWindow::setActionEnabled(const ActionId actionId, const bool enabled) {
    if (actionId == ActionId::OpenFileMenu || actionId == ActionId::OpenExportMenu ||
        actionId == ActionId::OpenAboutMenu) {
        editorPage_->setMenuEnabled(actionId, enabled);
        return;
    }
    actions_->setEnabled(actionId, enabled);
}

void UI::MainWindow::setActionActive(const ActionId actionId, const bool active) {
    actions_->setActive(actionId, active);
}

void UI::MainWindow::setSnapToolActive(const SnapTool option,
                                                   const bool active) {
    editorPage_->setSnapToolActive(option, active);
}

void UI::MainWindow::setActionVisible(const ActionId actionId, const bool visible) {
    if (actionId == ActionId::OpenFileMenu || actionId == ActionId::OpenExportMenu ||
        actionId == ActionId::OpenAboutMenu) {
        editorPage_->setMenuVisible(actionId, visible);
        return;
    }
    editorPage_->setActionVisible(actionId, visible);
}

void UI::MainWindow::setMenuEnabled(const ActionId menuAction, const bool enabled) {
    editorPage_->setMenuEnabled(menuAction, enabled);
}

void UI::MainWindow::setMenuVisible(const ActionId menuAction, const bool visible) {
    editorPage_->setMenuVisible(menuAction, visible);
}

void UI::MainWindow::setEditorPanelVisible(const EditorPanel panel, const bool visible) {
    editorPage_->setEditorPanelVisible(panel, visible);
}

void UI::MainWindow::setDocumentTabCreationEnabled(const bool enabled) {
    editorPage_->setDocumentTabCreationEnabled(enabled);
}

void UI::MainWindow::setDocumentTabCreationVisible(const bool visible) {
    editorPage_->setDocumentTabCreationVisible(visible);
}

void UI::MainWindow::setSketchActionsEnabled(const QVector<SketchAction>& actions,
                                             const bool enabled) {
    editorPage_->setSketchActionsEnabled(actions, enabled);
}

void UI::MainWindow::setSketchActionsVisible(const QVector<SketchAction>& actions,
                                             const bool visible) {
    editorPage_->setSketchActionsVisible(actions, visible);
}

void UI::MainWindow::setSketchActionsActive(const QVector<SketchAction>& actions,
                                            const bool active) {
    editorPage_->setSketchActionsActive(actions, active);
}

void UI::MainWindow::setToolNavigationButtonEnabled(const ToolStackPage page,
                                                    const bool enabled) {
    editorPage_->setToolNavigationButtonEnabled(page, enabled);
}

void UI::MainWindow::setToolNavigationButtonVisible(const ToolStackPage page,
                                                    const bool visible) {
    editorPage_->setToolNavigationButtonVisible(page, visible);
}

void UI::MainWindow::setToolNavigationPage(const ToolStackPage page) {
    editorPage_->setToolNavigationPage(page);
}

void UI::MainWindow::setSettings(const SettingsData& settings) {
    editorPage_->setSettings(settings);
    projectsDirectory_ = settings.defaultProjectsDirectory();
    scriptsDirectory_ = settings.defaultScriptsDirectory();
}

void UI::MainWindow::clearMainEditorRender() {
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(mainEditorRender_.data())) {
        disconnect(openGLWindow, &QOpenGLWindow::frameSwapped,
                   this, &MainWindow::revealEditorPage);
    }
    mainEditorRender_.clear();
    editorPage_->clearRender();
    revealEditorPage();
}

void UI::MainWindow::setMainEditorWindowRender(QWindow *renderWindow) {
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(mainEditorRender_.data())) {
        disconnect(openGLWindow, &QOpenGLWindow::frameSwapped,
                   this, &MainWindow::revealEditorPage);
    }
    mainEditorRender_ = renderWindow;
    editorPage_->setQWindowRender(renderWindow);
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(renderWindow)) {
        connect(openGLWindow, &QOpenGLWindow::frameSwapped,
                this, &MainWindow::revealEditorPage);
    }
}

void UI::MainWindow::setDofValue(const quint64 value) {
    editorPage_->setDofValue(value);
}

void UI::MainWindow::showNotification(const QString& message, const NotificationSeverity severity) {
    if (message.trimmed().isEmpty() || message.contains(QChar::Null)) {
        return;
    }
    if (!notificationToast_) {
        notificationToast_ = new NotificationToast(message, severity, this);
        if (auto *owner = windowHandle()) {
            connect(owner, &QWindow::screenChanged, notificationToast_,
                    [this]() { positionNotification(); }, Qt::QueuedConnection);
        }
    } else {
        notificationToast_->setMessage(message, severity);
    }
    positionNotification();
    if (!usesWayland()) {
        notificationToast_->raise();
    }
}

void UI::MainWindow::hideNotification() {
    if (!notificationToast_) {
        return;
    }
    notificationToast_->hide();
    notificationToast_->deleteLater();
    notificationToast_.clear();
}

bool UI::MainWindow::isNotificationPresentationReady() const {
    return notificationPresentationReady_;
}

void UI::MainWindow::setDocumentActionEnabled(const DocumentID documentId,
                                              const ActionId actionId,
                                              const bool enabled) {
    if (editorPage_->activeDocumentId() == documentId) {
        actions_->setEnabled(actionId, enabled);
    }
}

void UI::MainWindow::approveClose() {
    if (closeAnimationRunning_) {
        return;
    }
    closeAnimationRunning_ = true;
    if (!isVisible()) {
        closeApproved_ = true;
        close();
        return;
    }
    animateWindowOpacity(0.0, [this]() {
        closeApproved_ = true;
        close();
    });
}

void UI::MainWindow::resizeEvent(QResizeEvent *event) {
    BaseWindow::resizeEvent(event);
    positionNotification();
}

void UI::MainWindow::moveEvent(QMoveEvent *event) {
    BaseWindow::moveEvent(event);
    positionNotification();
}

void UI::MainWindow::positionNotification() {
    if (!notificationToast_) {
        return;
    }
    auto *display = screen();
    if (!display) {
        return;
    }
    // Wayland positions non-grabbing popups relative to their parent.
    const bool wayland = usesWayland();
    const QRect area = wayland ? QRect(mapToGlobal(QPoint()), size()) : display->availableGeometry();
    if (!area.isValid()) {
        return;
    }
    const QSize size = notificationToast_->sizeHint().boundedTo(area.size());
    const QPoint corner(width() - size.width() - Metrics::NOTIFICATION_CORNER_MARGIN,
                        height() - size.height() - Metrics::NOTIFICATION_CORNER_MARGIN);
    const QPoint position = mapToGlobal(corner);
    const qint32 x = qBound(area.x(), position.x(), area.x() + area.width() - size.width());
    const qint32 y = qBound(area.y(), position.y(), area.y() + area.height() - size.height());
    const QRect target(QPoint(x, y), size);
    if (!notificationToast_->windowHandle() || notificationToast_->screen() != display) {
        notificationToast_->hide();
        notificationToast_->setScreen(display);
    } else if (wayland && notificationToast_->geometry() != target) {
        // Qt 6.4 creates the xdg positioner when mapping the popup.
        notificationToast_->hide();
    }
    notificationToast_->setGeometry(target);
    if (notificationToast_->isHidden()) {
        notificationToast_->show();
    }
}

void UI::MainWindow::presentEditorPage() {
    if (editorPageTransitionPending_ && editorPage_->graphicsEffect()) {
        return;
    }
    const bool firstTransition = !hasShownEditor_ && isVisible() && isPageCurrent(startPage_);
    hasShownEditor_ = true;
    const auto *openGLWindow = qobject_cast<QOpenGLWindow *>(mainEditorRender_.data());
    const bool waitForFirstFrame = openGLWindow && !openGLWindow->isValid();
    const bool pageAlreadyCurrent = isPageCurrent(editorPage_);
    if (!pageAlreadyCurrent || waitForFirstFrame) {
        notificationPresentationReady_ = false;
    }
    editorPageTransitionPending_ = !pageAlreadyCurrent;
    editorWindowRevealPending_ = true;
    editorRevealPending_ = waitForFirstFrame;
    if (waitForFirstFrame) {
        editorRevealTimeout_.start(EDITOR_FIRST_FRAME_TIMEOUT_MS);
    } else {
        editorRevealTimeout_.stop();
    }

    const auto pageReady = [this]() {
        editorPageTransitionPending_ = false;
        editorPage_->setRenderVisible(true);
        updateNotificationPresentationReadiness();
    };
    if (firstTransition) {
        // The embedded native render window ignores the page's QWidget opacity effect.
        editorPage_->setRenderVisible(false);
        fadeInPage(editorPage_, pageReady);
    } else {
        setCurrentPage(editorPage_, !waitForFirstFrame, pageReady);
    }
    present(!waitForFirstFrame, [this]() {
        editorWindowRevealPending_ = false;
        updateNotificationPresentationReadiness();
    });
}

void UI::MainWindow::revealEditorPage() {
    if (!editorRevealPending_ || !isPageCurrent(editorPage_)) {
        return;
    }

    editorRevealPending_ = false;
    editorRevealTimeout_.stop();
    if (windowOpacity() == 1.0) {
        updateNotificationPresentationReadiness();
        return;
    }
    animateWindowOpacity(1.0, [this]() {
        updateNotificationPresentationReadiness();
    });
}

void UI::MainWindow::updateNotificationPresentationReadiness() {
    if (notificationPresentationReady_ || editorPageTransitionPending_ || editorWindowRevealPending_ ||
        editorRevealPending_ || !isPageCurrent(editorPage_)) {
        return;
    }
    notificationPresentationReady_ = true;
    emit notificationPresentationReady();
}

void UI::MainWindow::closeEvent(QCloseEvent *event) {
    if (!closeApproved_) {
        event->ignore();
        if (!closeAnimationRunning_) {
            emit closeRequested();
        }
        return;
    }
    closeApproved_ = false;
    closeAnimationRunning_ = false;
    const bool closingEditorPage = isPageCurrent(editorPage_);
    BaseWindow::closeEvent(event);
    if (closingEditorPage && event->isAccepted()) {
        emit editorWindowClosed();
    }
}
