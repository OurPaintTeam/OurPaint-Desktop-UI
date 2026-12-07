#include "LightEditorWindow.h"

#include <QCloseEvent>

#include "LightEditorPage.h"
#include "TopBarLightEditor.h"


namespace UI {
    class EditorPage;
}


UI::LightEditorWindow::LightEditorWindow(const ProjectData& data, QWidget* parent)
    : BaseEditorWindow(parent), projectData_(data){
    setProperty("enableMagneticSnap", true);
    initUI();
}


void UI::LightEditorWindow::initUI() {
    lightEditorPage_ = new LightEditorPage(this,projectData_);
    initEditor(lightEditorPage_);
    setWindowTitle(projectData_.name);
}


void UI::LightEditorWindow::setNotificationsEnabled(const bool enable) {
    includeNotificationManager(enable);
}

void UI::LightEditorWindow::setSettingsWidget(SettingsWidget* widget) {
    if (lightEditorPage_ && lightEditorPage_->getTopBar())
        { lightEditorPage_->getTopBar()->setSettingsWidget(widget); }
}

void UI::LightEditorWindow::setName(const QString& name) {
    setWindowTitle(name);
    projectData_.name=name;
    lightEditorPage_->setName(name);
}


qint64 UI::LightEditorWindow::id() const {
    return projectData_.id;
}

const UI::ProjectData& UI::LightEditorWindow::projectData() const { return projectData_; }

void UI::LightEditorWindow::requestHighlights(const bool enabled) {
    emit highlightStateRequested(projectData_.id, enabled);
}

UI::BaseEditorPage* UI::LightEditorWindow::getEditorPage() const { return lightEditorPage_; }

void UI::LightEditorWindow::setActiveTool(ToolsType tool) const {
        lightEditorPage_->setActiveTool(tool);
}

void UI::LightEditorWindow::setActiveTool(PrimitiveType tool) const {
        lightEditorPage_->setActiveTool(tool);
}

void UI::LightEditorWindow::setActiveTool(ConstraintType tool) const {
        lightEditorPage_->setActiveTool(tool);
}

void UI::LightEditorWindow::setHintConstraintTools(const QVector<ConstraintType>& vecTools) const {
        lightEditorPage_->setHintConstraintTools(vecTools);
}

void UI::LightEditorWindow::takeOffHintConstraintTools() const {
        lightEditorPage_->takeOffHint();
}

void UI::LightEditorWindow::closeEvent(QCloseEvent* event) {
    emit closeRequested(projectData_.id);
    BaseEditorWindow::closeEvent(event);
    if (event->isAccepted()) { emit windowClosed(); }
}
