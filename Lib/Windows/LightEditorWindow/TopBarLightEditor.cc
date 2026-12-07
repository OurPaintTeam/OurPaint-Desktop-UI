#include "TopBarLightEditor.h"

#include <QEvent>
#include <QPushButton>

#include "SettingsWidget.h"
#include "SideTool.h"


UI::TopBarLightEditor::TopBarLightEditor(QWidget *parent)
    : BaseEditorTopBar(parent) {
    createLightEditorWidgets();
    setObjectName(QStringLiteral("TopBarTab"));
    translate();
}


void UI::TopBarLightEditor::setDisplayName(const QString& name) {
    displayName_ = name;
    updateTitle();
}


void UI::TopBarLightEditor::updateTitle() const {
    if (title_) {
        title_->setText(displayName_.isEmpty() ? UI::TopBarLightEditor::tr("OurPaint") : displayName_);
    }
}


void UI::TopBarLightEditor::setLeftTool(SideTool *tool) {
    setLeftPanel(tool);
}


void UI::TopBarLightEditor::setRightTool(SideTool *tool) {
    setRightPanel(tool);
}


void UI::TopBarLightEditor::setConsole(QWidget *console) {
    BaseEditorTopBar::setConsole(console);
}


UI::SettingsWidget* UI::TopBarLightEditor::getSettingsWidget() const { return settingsWidget_.data(); }


void UI::TopBarLightEditor::setSettingsWidget(SettingsWidget *widget) {
    if (settingsWidget_ == widget) { return; }
    if (settingsConnection_) { disconnect(settingsConnection_); }
    settingsWidget_ = widget;
    if (!settingsWidget_) { return; }
    settingsConnection_ = connect(btnSettings_, &QPushButton::clicked, this, [this]() {
        if (!settingsWidget_) { return; }
        settingsWidget_->show();
        settingsWidget_->raise();
        settingsWidget_->activateWindow();
    });
}


void UI::TopBarLightEditor::createLightEditorWidgets() {
    title_ = new QLabel((""), this);
    title_->setObjectName(QStringLiteral("TitleOurPaint"));

    returnBtn_ = new QPushButton(this);
    connect(returnBtn_, &QPushButton::clicked, this, &TopBarLightEditor::returnLightEditorWindowTriggered);
    returnBtn_->setObjectName("ReturnTab");
    returnBtn_->setIcon(QIcon(":/Assets/icons/showHidePanels/home.svg"));

    addLeftWidget(title_);
    addLeftWidget(returnBtn_);

    setupSettings();
}


void UI::TopBarLightEditor::setupSettings() {
    btnSettings_ = new QPushButton(QStringLiteral("⚙"), this);
    btnSettings_->setObjectName(QStringLiteral("btnSettings"));
    btnSettings_->setFixedSize(QSize(32, 32));
    btnSettings_->setFocusPolicy(Qt::NoFocus);
    addCenterWidget(btnSettings_);
}


void UI::TopBarLightEditor::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::TopBarLightEditor::translate() const {
    if (returnBtn_) {
        returnBtn_->setToolTip(UI::TopBarLightEditor::tr("Return"));
    }
    if (btnSettings_) {
        btnSettings_->setToolTip(UI::TopBarLightEditor::tr("Settings"));
    }
}
