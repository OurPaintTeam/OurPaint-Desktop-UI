#include "BaseEditorWindow.h"

#include "BaseEditorPage.h"


UI::BaseEditorWindow::BaseEditorWindow(QWidget *parent)
    : BaseWindow(parent) {
}


void UI::BaseEditorWindow::setActiveTool(ToolsType tool) {
    if (editorPage_) { editorPage_->setActiveTool(tool); }
}


void UI::BaseEditorWindow::setActiveTool(PrimitiveType tool) {
    if (editorPage_) { editorPage_->setActiveTool(tool); }
}


void UI::BaseEditorWindow::setActiveTool(ConstraintType tool) {
    if (editorPage_) { editorPage_->setActiveTool(tool); }
}


void UI::BaseEditorWindow::setHintConstraintTools(const QVector<ConstraintType>& vecTools) {
    if (editorPage_) { editorPage_->setHintConstraintTools(vecTools); }
}

void UI::BaseEditorWindow::takeOffHint() {
    if (editorPage_) { editorPage_->takeOffHint(); }
}

void UI::BaseEditorWindow::setActiveID(const qint64& id) {
    if (editorPage_) { editorPage_->setActiveID(id); }
}


void UI::BaseEditorWindow::setQOpenGLPainter(QOpenGLWindow *engine) const {
    if (editorPage_) {
        editorPage_->setQOpenGLPainter(engine);
    }
}


void UI::BaseEditorWindow::setQWindowRender(QWindow *engine) const {
    if (editorPage_) {
        editorPage_->setQWindowRender(engine);
    }
}


void UI::BaseEditorWindow::setCommandConsoleEngine(QLineEdit *engine) const {
    if (editorPage_) {
        editorPage_->setCommandConsoleEngine(engine);
    }
}



void UI::BaseEditorWindow::initEditor(BaseEditorPage *editorPage) {
    editorPage_ = editorPage;
    setCentralWidget(editorPage_);


}
