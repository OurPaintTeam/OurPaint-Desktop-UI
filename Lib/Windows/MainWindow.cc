#include "MainWindow.h"

#ifdef Q_OS_WASM
#include "WebFileDrop.h"
#endif

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Actions/ActionSystem.h"
#include "../Localization/TranslationManager.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/EditorPage.h"
#ifndef OURPAINT_WASM
#include "../Pages/StartPage.h"
#endif
#include "../Widgets/NotificationToast.h"

#include <QCloseEvent>
#ifndef OURPAINT_WASM
#include <QDir>
#endif
#include <QFileDialog>
#ifdef OURPAINT_WASM
#include <QFileInfo>
#endif
#ifndef OURPAINT_WASM
#include <QOpenGLWindow>
#endif
#ifndef OURPAINT_WASM
#include <QStandardPaths>
#endif
#include <QMoveEvent>
#include <QResizeEvent>

#include <utility>

#ifndef OURPAINT_WASM
namespace {
    constexpr qint32 EDITOR_FIRST_FRAME_TIMEOUT_MS = 3000;
    constexpr qint32 EDITOR_REVEAL_RETRY_INTERVAL_MS = 50;
}
#endif

UI::MainWindow::MainWindow(QWidget *parent)
    : BaseWindow(WidgetName::MainWindow, TextId::ApplicationName, parent),
      actions_(new ActionSystem(this, this)),
#ifndef OURPAINT_WASM
      startPage_(new StartPage(*actions_, this)),
#endif
      editorPage_(new EditorPage(*actions_, this)) {
#ifdef OURPAINT_WASM
    setCentralWidget(editorPage_);
#else
    addPage(startPage_);
    addPage(editorPage_);
    connect(this, &BaseWindow::projectFileDropped, this, [this](const QString& path) {
        dispatchAction({ActionId::OpenDocumentFile, path});
    });
#endif
    connect(actions_, &ActionSystem::actionRequested, this, &MainWindow::routeAction);
    connect(editorPage_, &EditorPage::activeDocumentChanged, this, &MainWindow::activeDocumentChanged);
#ifndef OURPAINT_WASM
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
#endif
#ifdef Q_OS_WASM
    installWebFileDrop(*this);
#endif
}

#ifdef OURPAINT_WASM
UI::MainWindow::~MainWindow() {
#ifdef Q_OS_WASM
    removeWebFileDrop(*this);
#endif
}

void UI::MainWindow::acceptBrowserFile(const QString& name, const QByteArray& contents) {
    const QString fileName = QFileInfo(name).fileName();
    if (fileName.endsWith(QStringLiteral(".ourp"), Qt::CaseInsensitive)) {
        emit documentFileOpenRequested(fileName, contents);
    }
}

void UI::MainWindow::acceptBrowserScript(const QString& name, const QByteArray& contents) {
    const QString fileName = QFileInfo(name).fileName();
    if (fileName.endsWith(QStringLiteral(".txt"), Qt::CaseInsensitive)) {
        emit scriptFileOpenRequested(fileName, contents);
    }
}
#endif

void UI::MainWindow::dispatchAction(ActionRequest request) {
    actions_->dispatch(std::move(request));
}

void UI::MainWindow::routeAction(const ActionRequest& request) {
#ifdef OURPAINT_WASM
    if (editorPage_->handleLocalAction(request)) {
        return;
    }
    const bool documentActionsUnavailable = editorPage_->activeDocumentId() == 0;
#else
    const bool documentActionsUnavailable = !isPageCurrent(editorPage_);
    if (!documentActionsUnavailable && editorPage_->handleLocalAction(request)) {
        return;
    }
#endif
    if (documentActionsUnavailable &&
        (request.id == ActionId::ActivateSketchAction ||
#ifdef OURPAINT_WASM
         request.id == ActionId::DownloadDocument || request.id == ActionId::DownloadAllDocuments ||
#else
         request.id == ActionId::SaveDocument ||
#endif
         request.id == ActionId::Undo || request.id == ActionId::Redo || isExportAction(request.id))) {
        return;
    }
#ifdef OURPAINT_WASM
    const bool project = request.id == ActionId::OpenDocumentFile;
    if (!project && request.id != ActionId::OpenScriptFile) {
        emit actionRequested(request);
        return;
    }
    if (!std::holds_alternative<std::monostate>(request.payload)) {
        return;
    }

    const auto filter = project ? TextId::ProjectFileFilter : TextId::ScriptFileFilter;
    const QPointer<MainWindow> window(this);
    QFileDialog::getOpenFileContent(
        TranslationManager::translatedText(filter),
        [window, project](const QString& fileName, const QByteArray& contents) {
            if (!window) {
                return;
            }
            if (project) {
                window->acceptBrowserFile(fileName, contents);
            } else {
                window->acceptBrowserScript(fileName, contents);
            }
        });
#else
    const bool project = request.id == ActionId::OpenDocumentFile;
    if ((!project && request.id != ActionId::OpenScriptFile) ||
        !std::holds_alternative<std::monostate>(request.payload)) {
        emit actionRequested(request);
        return;
    }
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

#ifndef OURPAINT_WASM
void UI::MainWindow::showStartPage() {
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
#endif

#ifdef OURPAINT_WASM
void UI::MainWindow::showEditor() {
#else
void UI::MainWindow::showEditorPage() {
#endif
    presentEditor();
}

bool UI::MainWindow::activateDocumentTab(const DocumentID documentId) {
    if (!editorPage_->activateDocumentTab(documentId)) {
        return false;
    }
    presentEditor();
    return true;
}

#ifndef OURPAINT_WASM
void UI::MainWindow::setStartPageDocuments(const QVector<DocumentFileInfo>& documents) {
    startPage_->setDocuments(documents);
}

void UI::MainWindow::renameStartPageDocument(const QString& path, const QString& newName) {
    startPage_->renameDocument(path, newName);
}
#endif

void UI::MainWindow::showDocument(const DocumentInfo& document) {
    editorPage_->openDocument(document);
    presentEditor();
}

void UI::MainWindow::createDocumentTab(const DocumentInfo& document) {
    editorPage_->createDocumentTab(document);
    presentEditor();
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
#ifndef OURPAINT_WASM
    projectsDirectory_ = settings.defaultProjectsDirectory();
    scriptsDirectory_ = settings.defaultScriptsDirectory();
#endif
}

void UI::MainWindow::clearMainEditorRender() {
#ifndef OURPAINT_WASM
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(mainEditorRender_.data())) {
        disconnect(openGLWindow, &QOpenGLWindow::frameSwapped,
                   this, &MainWindow::revealEditorPage);
    }
    mainEditorRender_.clear();
#endif
    editorPage_->clearRender();
#ifndef OURPAINT_WASM
    revealEditorPage();
#endif
}

void UI::MainWindow::setMainEditorWindowRender(QWindow *renderWindow) {
#ifndef OURPAINT_WASM
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(mainEditorRender_.data())) {
        disconnect(openGLWindow, &QOpenGLWindow::frameSwapped,
                   this, &MainWindow::revealEditorPage);
    }
    mainEditorRender_ = renderWindow;
#endif
    editorPage_->setQWindowRender(renderWindow);
#ifndef OURPAINT_WASM
    if (auto *openGLWindow = qobject_cast<QOpenGLWindow *>(renderWindow)) {
        connect(openGLWindow, &QOpenGLWindow::frameSwapped,
                this, &MainWindow::revealEditorPage);
    }
#endif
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
    } else {
        notificationToast_->setMessage(message, severity);
    }
    positionNotification();
    notificationToast_->show();
    notificationToast_->raise();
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
#ifdef OURPAINT_WASM
    return isVisible();
#else
    return notificationPresentationReady_;
#endif
}

void UI::MainWindow::setDocumentActionEnabled(const DocumentID documentId,
                                              const ActionId actionId,
                                              const bool enabled) {
    if (editorPage_->activeDocumentId() == documentId) {
        actions_->setEnabled(actionId, enabled);
    }
}

#ifdef OURPAINT_WASM
UI::DocumentID UI::MainWindow::activeDocumentId() const {
    return editorPage_->activeDocumentId();
}
#endif

void UI::MainWindow::approveClose() {
#ifdef OURPAINT_WASM
    closeApproved_ = true;
    close();
#else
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
#endif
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
    const QPoint localPosition(width() - notificationToast_->width() - Metrics::NOTIFICATION_CORNER_MARGIN,
                               height() - notificationToast_->height() - Metrics::NOTIFICATION_CORNER_MARGIN);
    notificationToast_->move(mapToGlobal(localPosition));
}

#ifdef OURPAINT_WASM
void UI::MainWindow::presentEditor() {
    if (!isVisible()) {
        present();
        emit notificationPresentationReady();
    }
}
#else
void UI::MainWindow::presentEditor() {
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

    setCurrentPage(editorPage_, !waitForFirstFrame, [this]() {
        editorPageTransitionPending_ = false;
        updateNotificationPresentationReadiness();
    });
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

#endif

void UI::MainWindow::closeEvent(QCloseEvent *event) {
    if (!closeApproved_) {
        event->ignore();
#ifdef OURPAINT_WASM
        emit closeRequested();
#else
        if (!closeAnimationRunning_) {
            emit closeRequested();
        }
#endif
        return;
    }
    closeApproved_ = false;
#ifdef OURPAINT_WASM
    constexpr bool closingEditorPage = true;
#else
    closeAnimationRunning_ = false;
    const bool closingEditorPage = isPageCurrent(editorPage_);
#endif
    BaseWindow::closeEvent(event);
    if (closingEditorPage && event->isAccepted()) {
        emit editorWindowClosed();
    }
}
