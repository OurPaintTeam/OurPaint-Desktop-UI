#include "LightEditorWindow.h"

#include "../Appearance/Metrics.h"
#include "../Actions/ActionSystem.h"
#include "../Controls/WidgetName.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/LightEditorPage.h"

#include <QCloseEvent>
#include <QOpenGLWidget>

UI::LightEditorWindow::LightEditorWindow(const DocumentInfo& document, QWidget *parent)
    : BaseWindow(WidgetName::LightEditorWindow, TextId::LightEditorTitle, parent),
      documentId_(document.id) {
    actions_ = new ActionSystem(this, this, ActionSystem::Scope::LightEditor);
    connect(actions_, &ActionSystem::actionRequested, this, &LightEditorWindow::actionRequested);
    page_ = new LightEditorPage(document, *actions_, this);
    addPage(page_);
}

bool UI::LightEditorWindow::isClosing() const {
    return closing_;
}

void UI::LightEditorWindow::approveClose() {
    closeApproved_ = true;
    closing_ = true;
    close();
}

void UI::LightEditorWindow::setQOpenGLRender(QOpenGLWidget *renderWidget) {
    page_->setQOpenGLRender(renderWidget);
}

void UI::LightEditorWindow::setQWindowRender(QWindow *renderWindow) {
    page_->setQWindowRender(renderWindow);
}

void UI::LightEditorWindow::setDofValue(const quint64 value) {
    page_->setDofValue(value);
}

void UI::LightEditorWindow::setDocumentName(const QString& name) {
    page_->setDocumentName(name);
}

void UI::LightEditorWindow::setDocumentActionEnabled(const ActionId actionId,
                                                      const bool enabled) {
    actions_->setEnabled(actionId, enabled);
}

void UI::LightEditorWindow::closeEvent(QCloseEvent *event) {
    if (!closeApproved_) {
        event->ignore();
        emit closeRequested(documentId_);
        return;
    }
    closeApproved_ = false;
    BaseWindow::closeEvent(event);
    closing_ = event->isAccepted();
    if (closing_) {
        emit closedRequested(documentId_);
    }
}
