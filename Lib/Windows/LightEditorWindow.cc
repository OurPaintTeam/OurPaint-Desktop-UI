#include "LightEditorWindow.h"

#include <QCloseEvent>
#include <QWindow>

#include "../Actions/ActionSystem.h"
#include "../Controls/WidgetName.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/LightEditorPage.h"

UI::LightEditorWindow::LightEditorWindow(const DocumentInfo &document, QWidget *parent)
    : BaseWindow(WidgetName::LightEditorWindow, TextId::LightEditorTitle, parent), documentId_(document.id) {
    actions_ = new ActionSystem(this, this, ActionSystem::Scope::LightEditor);
    connect(actions_, &ActionSystem::actionRequested, this, &LightEditorWindow::actionRequested);
    page_ = new LightEditorPage(document, *actions_, this);
    addPage(page_);
    const auto done = [this]() { page_->setFramePending(false); };
    connect(&firstFrameWaiter_, &FirstFrameWaiter::ready, this, done);
    connect(&firstFrameWaiter_, &FirstFrameWaiter::renderDestroyed, this, done);
}

bool UI::LightEditorWindow::isClosing() const { return closing_; }

void UI::LightEditorWindow::approveClose() {
    if (closing_) {
        return;
    }
    closing_ = true;
    firstFrameWaiter_.cancel();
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

void UI::LightEditorWindow::setQWindowRender(QWindow *renderWindow) {
    if (!renderWindow || render_ == renderWindow) {
        return;
    }
    render_ = renderWindow;
    firstFrameWaiter_.start(renderWindow);
    page_->setFramePending(firstFrameWaiter_.isWaiting());
    page_->setQWindowRender(renderWindow);
}

void UI::LightEditorWindow::setDofValue(const quint64 value) { page_->setDofValue(value); }

void UI::LightEditorWindow::setDocumentName(const QString &name) { page_->setDocumentName(name); }

void UI::LightEditorWindow::setUndoRedoShortcutsEnabled(const bool enabled) { actions_->setUndoRedoShortcutsEnabled(enabled); }

void UI::LightEditorWindow::setDocumentActionEnabled(const ActionId actionId, const bool enabled) { actions_->setEnabled(actionId, enabled); }

void UI::LightEditorWindow::setDocumentActionActive(const ActionId actionId, const bool active) { actions_->setActive(actionId, active); }

void UI::LightEditorWindow::setDocumentActionVisible(const ActionId actionId, const bool visible) { actions_->setVisible(actionId, visible); }

bool UI::LightEditorWindow::acceptsProjectFileDrops() const { return false; }

void UI::LightEditorWindow::closeEvent(QCloseEvent *event) {
    if (!closeApproved_) {
        event->ignore();
        if (!closing_) {
            emit closeRequested(documentId_);
        }
        return;
    }
    closeApproved_ = false;
    BaseWindow::closeEvent(event);
    closing_ = event->isAccepted();
    if (closing_) {
        emit closedRequested(documentId_);
    }
}
