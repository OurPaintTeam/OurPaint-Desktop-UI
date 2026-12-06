#include "EditorWindow.h"

#include <QCloseEvent>

#include "EditorPage.h"
#include "TabBar.h"
#include "NavigationWidget.h"
#include "TopBarEditor.h"
#include "SettingsWidget.h"


namespace UI {
}


UI::EditorWindow::EditorWindow(QWidget* parent)
    : BaseEditorWindow(parent){
    initUI();
}


void UI::EditorWindow::initUI() {
    editorPage_ = new EditorPage(this);
    initEditor(editorPage_);

    connect(editorPage_, &EditorPage::openFileTriggered, this, &EditorWindow::openFileTriggered);
    connect(editorPage_, &EditorPage::createFileTriggered, this, &EditorWindow::createFileTriggered);
    connect(editorPage_, &EditorPage::scriptTriggered, this, &EditorWindow::onOpenScriptTriggered);

    if (auto* tabBar = editorPage_->getTabBar()) {
        connect(tabBar, &TabBar::renameTabTriggered, this, &EditorWindow::renameTabTriggered);
        connect(tabBar, &TabBar::setActiveTabTriggered, this, &EditorWindow::setActiveTabTriggered);
        connect(tabBar, &TabBar::removeTabTriggered, this, &EditorWindow::removeTabTriggered);
        connect(tabBar, &TabBar::closeTabTriggered, this, &EditorWindow::closeTabTriggered);
        connect(tabBar, &TabBar::openLightEditorWindowTriggered, this, &EditorWindow::openLightEditorWindowTriggered);
    }
    if (auto* navigation = editorPage_->getNavigationWidget()) {
        connect(navigation, &NavigationWidget::goToStartWindowTriggered,
                this, &EditorWindow::goToStartWindowTriggered);
        connect(navigation, &NavigationWidget::closeApplicationTriggered,
                this, &EditorWindow::closeApplicationTriggered);
    }
    if (auto* topBar = editorPage_->getTopBar()) {
        const auto connectSettingsWidget = [this](SettingsWidget* widget) {
            if (widget) { connect(widget, &SettingsWidget::settingsChanged, this, &EditorWindow::settingsChanged); }
        };
        connectSettingsWidget(topBar->getSettingsWidget());
        connect(topBar, &TopBarEditor::settingsWidgetCreated, this, connectSettingsWidget);
    }

}


void UI::EditorWindow::setDefaultProjectPath(const QString& path) {
    if (editorPage_) {
        editorPage_->setDefaultProjectPath(path);
    }
}

void UI::EditorWindow::setDefaultScriptPath(const QString& path) {
    if (editorPage_) {
        editorPage_->setDefaultScriptPath(path);
    }
}


void UI::EditorWindow::addTabSlot(const ProjectData& data) const {
    if (editorPage_) {
        editorPage_->onAddTabSlot(data);
    }
}


void UI::EditorWindow::deleteTabSlot( const qint64 id) const {
    if (editorPage_) {
        editorPage_->onDeleteTabSlot(id);
    }
}


void UI::EditorWindow::renameTabSlot(ProjectData& data) const {
    if (editorPage_) {
        editorPage_->onRenameTabSlot(data);
        editorPage_->setActiveID(data.id);
    }
}


void UI::EditorWindow::closeEvent(QCloseEvent* event) {
    emit closeApplicationTriggered();
    BaseEditorWindow::closeEvent(event);
}


