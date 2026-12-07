#include "LightEditorPage.h"

#include <QVBoxLayout>
#include <utility>

#include "SideTool.h"
#include "TopBarLightEditor.h"
#include "DocumentTypes.h"


UI::LightEditorPage::LightEditorPage(QWidget *parent, ProjectData data)
    : BaseEditorPage(parent), projectData_(data) {
    setObjectName(QStringLiteral("TabPage"));
    initUI();
    setActiveID(data.id);
}


void UI::LightEditorPage::setName(const QString& name) {
    topBar_->setDisplayName(name);
    projectData_.name = name;
}


UI::TopBarLightEditor* UI::LightEditorPage::getTopBar() const { return topBar_; }


void UI::LightEditorPage::initUI() {
    initBaseEditorPage();

    topBar_ = new TopBarLightEditor(this);
    topBar_->setDisplayName(projectData_.name);
    mainLayout_->insertWidget(0, topBar_);

    leftTool_ = new SideTool(mainArea_);
    rightTool_ = new SideTool(mainArea_);

    centerWidget_ = createWorkspacePage(mainArea_);

    rootLayout_->addWidget(leftTool_);
    rootLayout_->addWidget(centerWidget_, 1);
    rootLayout_->addWidget(rightTool_);

    topBar_->setConsole(consoleWrapper_);
    topBar_->setLeftTool(leftTool_);
    topBar_->setRightTool(rightTool_);

    leftTool_->hide();
    rightTool_->hide();
    topBar_->setConsoleButtonEnabled(false);
}
