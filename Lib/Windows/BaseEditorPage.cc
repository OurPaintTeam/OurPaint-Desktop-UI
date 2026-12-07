#include "BaseEditorPage.h"

#include <QHBoxLayout>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWindow>

#include "CommandConsole.h"
#include "../Widgets/PainterWidget.h"
#include "ToolBar.h"
#include "ToolbarNavigationWidget.h"

namespace {
    constexpr int LAYOUT_MARGIN = 0;
    constexpr int LAYOUT_SPACING = 0;
    constexpr int PADDING_HORIZONTAL = 10;
    constexpr int PADDING_BOTTOM = 10;
} // namespace


UI::BaseEditorPage::BaseEditorPage(QWidget *parent)
    : BasePage(parent) {
}


qint64 UI::BaseEditorPage::activeID() const {
    return activeID_;
}


UI::ToolBar* UI::BaseEditorPage::getToolBar() const { return toolBar_; }
UI::CommandConsole* UI::BaseEditorPage::getCommandConsole() const { return console_; }
UI::PainterWidget* UI::BaseEditorPage::getPainterWidget() const { return painter_; }
UI::PainterWidget* UI::BaseEditorPage::getRenderWidget() const { return painter_ ? painter_ : nullptr; }
QLabel* UI::BaseEditorPage::getStatisticsField() const { return toolBar_ ? toolBar_->getStatisticsField() : nullptr; }


void UI::BaseEditorPage::setQOpenGLPainter(QOpenGLWindow *engine) const {
    if (painter_) {
        painter_->setQOpenGL(engine);
    }
}


void UI::BaseEditorPage::setQWindowRender(QWindow *engine) const {
    if (painter_) {
        painter_->setQWindowRender(engine);
    }
}


void UI::BaseEditorPage::setActiveTool(ToolsType tool) {
    if (toolBar_) { toolBar_->setActiveTool(tool); }
}


void UI::BaseEditorPage::setActiveTool(PrimitiveType tool) {
    if (toolBar_) { toolBar_->setActiveTool(tool); }
}


void UI::BaseEditorPage::setHintConstraintTools(const QVector<ConstraintType>& vecTools) {
    if (toolBar_) { toolBar_->setHintConstraintTools(vecTools); }
}


void UI::BaseEditorPage::setHintTool(ToolsType tool) { if (toolBar_) { toolBar_->setHintTool(tool); } }
void UI::BaseEditorPage::setHintTool(PrimitiveType tool) { if (toolBar_) { toolBar_->setHintTool(tool); } }
void UI::BaseEditorPage::setHintTool(ConstraintType tool) { if (toolBar_) { toolBar_->setHintTool(tool); } }
void UI::BaseEditorPage::setHintAllTools() { if (toolBar_) { toolBar_->setHintAllTools(); } }


void UI::BaseEditorPage::setHintTools(const QVector<ToolsType>& tools) {
    if (toolBar_) { toolBar_->setHintTools(tools); }
}


void UI::BaseEditorPage::setHintTools(const QVector<PrimitiveType>& tools) {
    if (toolBar_) { toolBar_->setHintTools(tools); }
}


void UI::BaseEditorPage::setHintTools(const QVector<ConstraintType>& tools) {
    if (toolBar_) { toolBar_->setHintTools(tools); }
}


void UI::BaseEditorPage::takeOffHint() {
    if (toolBar_) { toolBar_->takeOffHint(); }
}


void UI::BaseEditorPage::setActiveTool(const ConstraintType type) {
    if (toolBar_) { toolBar_->setActiveTool(type); }
}


void UI::BaseEditorPage::setActiveID(const qint64 id) {
    activeID_ = id;
}


void UI::BaseEditorPage::initBaseEditorPage() {
    initBasePage();

    rootLayout_ = new QHBoxLayout(mainArea_);
    rootLayout_->setContentsMargins(LAYOUT_MARGIN, LAYOUT_MARGIN, LAYOUT_MARGIN, LAYOUT_MARGIN);
    rootLayout_->setSpacing(LAYOUT_SPACING);
}


void UI::BaseEditorPage::onWorkspaceModeChanged(const WorkspaceMode mode) {
    if (!toolBar_) {
        return;
    }

    switch (mode) {
        case WorkspaceMode::Sketching:
            toolBar_->setMode(mode);
            break;

        case WorkspaceMode::Appearance:
            toolBar_->setMode(mode);
            break;
    }
}


QWidget* UI::BaseEditorPage::createWorkspacePage(QWidget *parent) {
    auto *workspacePage = new QWidget(parent);
    workspacePage->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    workspaceLayout_ = new QVBoxLayout(workspacePage);
    workspaceLayout_->setContentsMargins(LAYOUT_MARGIN, LAYOUT_MARGIN, LAYOUT_MARGIN, LAYOUT_MARGIN);
    workspaceLayout_->setSpacing(LAYOUT_SPACING);

    navigationStrip_ = new ToolbarNavigationWidget(workspacePage);
    workspaceLayout_->addWidget(navigationStrip_);
    connect(navigationStrip_, &ToolbarNavigationWidget::modeChanged,
            this, &BaseEditorPage::onWorkspaceModeChanged);

    toolBar_ = new ToolBar(workspacePage);
    toolBar_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    workspaceLayout_->addWidget(toolBar_);

    painterWrapper_ = new QWidget(workspacePage);
    painterWrapper_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    painterLayout_ = new QVBoxLayout(painterWrapper_);
    painterLayout_->setContentsMargins(PADDING_HORIZONTAL, 0, PADDING_HORIZONTAL, PADDING_BOTTOM);
    painterLayout_->setSpacing(LAYOUT_SPACING);

    painter_ = new PainterWidget(painterWrapper_);
    painterLayout_->addWidget(painter_);
    workspaceLayout_->addWidget(painterWrapper_, 1);

    consoleWrapper_ = new QWidget(workspacePage);
    consoleWrapper_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    consoleWrapper_->setMinimumHeight(0);
    consoleLayout_ = new QHBoxLayout(consoleWrapper_);
    consoleLayout_->setContentsMargins(PADDING_HORIZONTAL, 0, PADDING_HORIZONTAL, 0);
    consoleLayout_->setSpacing(LAYOUT_SPACING);

    console_ = new CommandConsole(consoleWrapper_);
    consoleLayout_->addWidget(console_);
    workspaceLayout_->addWidget(consoleWrapper_);
    workspaceLayout_->setStretchFactor(toolBar_, 0);
    workspaceLayout_->setStretchFactor(painterWrapper_, 1);
    workspaceLayout_->setStretchFactor(consoleWrapper_, 0);


    return workspacePage;
}
