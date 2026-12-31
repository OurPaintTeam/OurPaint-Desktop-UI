#include "MainWindow.h"

#include <QCloseEvent>
#include <QMoveEvent>
#include <QResizeEvent>
#include <QScreen>
#include <QWindow>
#include <utility>

#include "../Actions/ActionSystem.h"
#include "../Appearance/Metrics/NotificationMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/EditorPage.h"
#include "../Pages/StartPage.h"
#include "../Widgets/NotificationToast.h"
#include "WindowPlatform.h"

UI::MainWindow::MainWindow(QWidget* parent)
    : BaseWindow(WidgetName::MainWindow, TextId::ApplicationName, parent),
      actions_(new ActionSystem(this, this)),
      startPage_(new StartPage(*actions_, this)),
      editorPage_(new EditorPage(*actions_, this)) {
    addPage(startPage_);
    addPage(editorPage_);
    connect(this, &BaseWindow::projectFileDropped, this, [this](const QString& path) {
        const auto selected = files_.droppedProject(path);
        if (!selected.isEmpty()) {
            dispatchAction({ActionId::OpenDocumentFile, selected});
        }
    });
    connect(actions_, &ActionSystem::actionRequested, this, &MainWindow::routeAction);
    connect(editorPage_, &EditorPage::consoleCommandEntered, this, &MainWindow::consoleCommandEntered);
    connect(editorPage_, &EditorPage::activeDocumentChanged, this, &MainWindow::activeDocumentChanged);
    connect(editorPage_, &EditorPage::recentFilesHovered, this, &MainWindow::recentFilesHovered);
    connect(editorPage_, &EditorPage::documentTabsEmpty, this, &MainWindow::showStartPage);
    connect(&firstFrameWaiter_, &FirstFrameWaiter::ready, this, &MainWindow::revealEditorPage);
    connect(&firstFrameWaiter_, &FirstFrameWaiter::renderDestroyed, this, &MainWindow::revealEditorPage);
}

void UI::MainWindow::dispatchAction(ActionRequest request) { actions_->dispatch(std::move(request)); }

void UI::MainWindow::finishConsoleSubmission(const QString& error) { editorPage_->finishConsoleSubmission(error); }

void UI::MainWindow::routeAction(const ActionRequest& request) {
    if (!canHostDialog()) {
        return;
    }
    if (isPageCurrent(editorPage_)) {
        if (editorPage_->handleLocalAction(request)) {
            return;
        }
    } else if (request.id == ActionId::ActivateSketchAction || request.id == ActionId::SaveDocument || request.id == ActionId::Undo ||
               request.id == ActionId::Redo || isExportAction(request.id)) {
        return;
    }
    const bool project = request.id == ActionId::OpenDocumentFile;
    if ((!project && request.id != ActionId::OpenScriptFile) || !std::holds_alternative<std::monostate>(request.payload)) {
        emit actionRequested(request);
        return;
    }
    files_.choose(this, request.id, [window = QPointer<MainWindow>(this), id = request.id](const QString& path) {
        if (window && !window->isClosing() && !path.isEmpty()) {
            window->dispatchAction({id, path});
        }
    });
}

void UI::MainWindow::showStartPage() {
    if (isClosing()) {
        return;
    }
    const bool notify = !isNotificationPresentationReady();
    firstFrameWaiter_.cancel();
    editorPage_->setFramePending(false);
    phase_ = Phase::StartPage;
    editorPage_->setRenderVisible(true);
    if (notify) {
        emit notificationPresentationReady();
    }
    setCurrentPage(startPage_);
    emit startPageShown();
    present();
}

void UI::MainWindow::showEditorPage() { presentEditorPage(); }

bool UI::MainWindow::activateDocumentTab(const DocumentID documentId) {
    if (!editorPage_->activateDocumentTab(documentId)) {
        return false;
    }
    presentEditorPage();
    return true;
}

void UI::MainWindow::setStartPageDocuments(const QVector<DocumentFileInfo>& documents) { startPage_->setDocuments(documents); }

void UI::MainWindow::setRecentFiles(const QStringList& fullPaths) { editorPage_->setRecentFiles(fullPaths); }

void UI::MainWindow::renameStartPageDocument(const QString& path, const QString& newName) { startPage_->renameDocument(path, newName); }

UI::DocumentInfo UI::MainWindow::activeDocument() const { return isPageCurrent(editorPage_) && !isClosing() ? editorPage_->activeDocument() : DocumentInfo{}; }

void UI::MainWindow::showDocument(const DocumentInfo& document) {
    editorPage_->openDocument(document);
    presentEditorPage();
}

void UI::MainWindow::createDocumentTab(const DocumentInfo& document) {
    editorPage_->createDocumentTab(document);
    presentEditorPage();
}

void UI::MainWindow::updateDocumentTabInfo(const DocumentInfo& document) { editorPage_->updateDocumentTabInfo(document); }

void UI::MainWindow::renameDocumentTab(const DocumentID documentId, const QString& newName) { editorPage_->renameDocumentTab(documentId, newName); }

void UI::MainWindow::closeDocumentTab(const DocumentID documentId) { editorPage_->closeDocumentTab(documentId); }

void UI::MainWindow::setConstructionTreeModel(const DocumentID documentId, QAbstractItemModel* model) {
    if (editorPage_->activeDocumentId() == documentId) {
        editorPage_->setConstructionTreeModel(model);
    }
}

void UI::MainWindow::setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, const bool visible) {
    editorPage_->setConstraintButtonsVisible(constraints, visible);
}

void UI::MainWindow::setToolButtonsHighlighted(const QVector<SketchAction>& actions, const bool highlighted) {
    editorPage_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::MainWindow::setActionEnabled(const ActionId actionId, const bool enabled) {
    if (actionId == ActionId::OpenFileMenu || actionId == ActionId::OpenExportMenu || actionId == ActionId::OpenAboutMenu) {
        editorPage_->setMenuEnabled(actionId, enabled);
        return;
    }
    actions_->setEnabled(actionId, enabled);
}

void UI::MainWindow::setActionActive(const ActionId actionId, const bool active) { actions_->setActive(actionId, active); }

void UI::MainWindow::setSnapToolActive(const SnapTool option, const bool active) { editorPage_->setSnapToolActive(option, active); }

void UI::MainWindow::setActionVisible(const ActionId actionId, const bool visible) {
    if (actionId == ActionId::OpenFileMenu || actionId == ActionId::OpenExportMenu || actionId == ActionId::OpenAboutMenu) {
        editorPage_->setMenuVisible(actionId, visible);
        return;
    }
    editorPage_->setActionVisible(actionId, visible);
}

void UI::MainWindow::setMenuEnabled(const ActionId menuAction, const bool enabled) { editorPage_->setMenuEnabled(menuAction, enabled); }

void UI::MainWindow::setMenuVisible(const ActionId menuAction, const bool visible) { editorPage_->setMenuVisible(menuAction, visible); }

void UI::MainWindow::setEditorPanelVisible(const EditorPanel panel, const bool visible) { editorPage_->setEditorPanelVisible(panel, visible); }

void UI::MainWindow::setDocumentTabCreationEnabled(const bool enabled) { editorPage_->setDocumentTabCreationEnabled(enabled); }

void UI::MainWindow::setDocumentTabCreationVisible(const bool visible) { editorPage_->setDocumentTabCreationVisible(visible); }

void UI::MainWindow::setSketchActionsEnabled(const QVector<SketchAction>& actions, const bool enabled) {
    editorPage_->setSketchActionsEnabled(actions, enabled);
}

void UI::MainWindow::setSketchActionsVisible(const QVector<SketchAction>& actions, const bool visible) {
    editorPage_->setSketchActionsVisible(actions, visible);
}

void UI::MainWindow::setSketchActionsActive(const QVector<SketchAction>& actions, const bool active) { editorPage_->setSketchActionsActive(actions, active); }

void UI::MainWindow::setToolNavigationButtonEnabled(const ToolStackPage page, const bool enabled) {
    editorPage_->setToolNavigationButtonEnabled(page, enabled);
}

void UI::MainWindow::setToolNavigationButtonVisible(const ToolStackPage page, const bool visible) {
    editorPage_->setToolNavigationButtonVisible(page, visible);
}

void UI::MainWindow::setToolNavigationPage(const ToolStackPage page) { editorPage_->setToolNavigationPage(page); }

void UI::MainWindow::setSettings(const SettingsData& settings) {
    editorPage_->setSettings(settings);
    files_.setDirectories(settings.defaultProjectsDirectory(), settings.defaultScriptsDirectory());
}

void UI::MainWindow::clearMainEditorRender() {
    firstFrameWaiter_.cancel();
    editorPage_->setFramePending(false);
    mainEditorRender_.clear();
    editorPage_->clearRender();
    revealEditorPage();
}

void UI::MainWindow::setMainEditorWindowRender(QWindow* renderWindow) {
    if (!renderWindow || mainEditorRender_ == renderWindow) {
        return;
    }
    firstFrameWaiter_.cancel();
    editorPage_->setFramePending(false);
    mainEditorRender_ = renderWindow;
    editorPage_->setQWindowRender(renderWindow);
    if (phase_ == Phase::EnteringEditor) {
        editorPage_->setRenderVisible(false);
    }
    if (!isPresentingEditor()) {
        return;
    }
    firstFrameWaiter_.start(mainEditorRender_);
    editorPage_->setFramePending(firstFrameWaiter_.isWaiting());
    if (phase_ == Phase::RevealingEditor && firstFrameWaiter_.isWaiting()) {
        stopWindowOpacityAnimation();
        phase_ = Phase::WaitingForFrame;
        if (!usesWayland()) {
            setWindowOpacity(0.0);
        }
    }
    revealEditorPage();
}

void UI::MainWindow::setDofValue(const quint64 value) { editorPage_->setDofValue(value); }

void UI::MainWindow::showNotification(const QString& message, const NotificationSeverity severity) {
    if (message.trimmed().isEmpty() || message.contains(QChar::Null)) {
        return;
    }
    if (!notificationToast_) {
        notificationToast_ = new NotificationToast(message, severity, this);
        if (auto* owner = windowHandle()) {
            connect(owner, &QWindow::screenChanged, notificationToast_, [this]() { positionNotification(); }, Qt::QueuedConnection);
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

bool UI::MainWindow::isNotificationPresentationReady() const { return phase_ == Phase::StartPage || phase_ == Phase::Editor; }

bool UI::MainWindow::canHostDialog() const { return !isClosing() && phase_ != Phase::Closed; }

void UI::MainWindow::setUndoRedoShortcutsEnabled(const bool enabled) { actions_->setUndoRedoShortcutsEnabled(enabled); }

bool UI::MainWindow::tracksDocument(DocumentID documentId) const { return actions_->tracksDocument(documentId); }

void UI::MainWindow::setDocumentActionEnabled(const DocumentID documentId, const ActionId actionId, const bool enabled) {
    actions_->setDocumentEnabled(documentId, actionId, enabled);
}

bool UI::MainWindow::isClosing() const { return phase_ == Phase::Closing || phase_ == Phase::CloseApproved; }

void UI::MainWindow::approveClose() {
    if (isClosing()) {
        return;
    }
    phase_ = Phase::Closing;
    firstFrameWaiter_.cancel();
    editorPage_->setFramePending(false);
    const auto finishClose = [this]() {
        phase_ = Phase::CloseApproved;
        close();
    };
    if (isVisible()) {
        animateWindowOpacity(0.0, finishClose);
    } else {
        finishClose();
    }
}

void UI::MainWindow::resizeEvent(QResizeEvent* event) {
    BaseWindow::resizeEvent(event);
    positionNotification();
}

void UI::MainWindow::moveEvent(QMoveEvent* event) {
    BaseWindow::moveEvent(event);
    positionNotification();
}

void UI::MainWindow::positionNotification() {
    if (!notificationToast_) {
        return;
    }
    auto* display = screen();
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
    const QPoint corner(width() - size.width() - Metrics::Notifications::NOTIFICATION_CORNER_MARGIN,
                        height() - size.height() - Metrics::Notifications::NOTIFICATION_CORNER_MARGIN);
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

bool UI::MainWindow::isPresentingEditor() const {
    return phase_ == Phase::EnteringEditor || phase_ == Phase::WaitingForFrame || phase_ == Phase::RevealingEditor;
}

void UI::MainWindow::presentEditorPage() {
    if (isClosing() || isPresentingEditor()) {
        return;
    }
    firstFrameWaiter_.start(mainEditorRender_);
    editorPage_->setFramePending(firstFrameWaiter_.isWaiting());
    if (phase_ == Phase::Editor && !firstFrameWaiter_.isWaiting()) {
        present();
        return;
    }

    const bool firstTransition = !hasShownEditor_ && isVisible() && isPageCurrent(startPage_);
    hasShownEditor_ = true;
    phase_ = Phase::EnteringEditor;
    const auto pageReady = [this]() { editorPageEntered(); };
    if (firstTransition) {
        // Give the editor one opaque paint before exposing the document window.
        editorPage_->setRenderVisible(false);
        showPageBeforeRender(editorPage_, pageReady);
    } else {
        // Reveal only after both the page transition and the frame wait have finished.
        setCurrentPage(editorPage_, false, pageReady);
    }
}

void UI::MainWindow::editorPageEntered() {
    if (phase_ != Phase::EnteringEditor) {
        return;
    }
    editorPage_->setRenderVisible(true);
    phase_ = Phase::WaitingForFrame;
    present(false);
    revealEditorPage();
}

void UI::MainWindow::revealEditorPage() {
    editorPage_->setFramePending(firstFrameWaiter_.isWaiting());
    if (phase_ != Phase::WaitingForFrame || firstFrameWaiter_.isWaiting()) {
        return;
    }
    phase_ = Phase::RevealingEditor;
    if (windowOpacity() == 1.0) {
        finishEditorReveal();
        return;
    }
    animateWindowOpacity(1.0, [this]() { finishEditorReveal(); });
}

void UI::MainWindow::finishEditorReveal() {
    if (phase_ != Phase::RevealingEditor) {
        return;
    }
    phase_ = Phase::Editor;
    emit notificationPresentationReady();
}

void UI::MainWindow::closeEvent(QCloseEvent* event) {
    if (phase_ != Phase::CloseApproved) {
        event->ignore();
        if (!isClosing()) {
            emit closeRequested();
        }
        return;
    }
    phase_ = Phase::Closed;
    const bool closingEditorPage = isPageCurrent(editorPage_);
    BaseWindow::closeEvent(event);
    if (closingEditorPage && event->isAccepted()) {
        emit editorWindowClosed();
    }
}
