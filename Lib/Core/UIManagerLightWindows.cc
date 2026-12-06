#include "UIManager.h"
#include "DocumentRegistry.h"
#include "WindowManager.h"

#include "LightEditorWindow.h"
#include "LightEditorPage.h"
#include "TopBarLightEditor.h"
#include "SettingsWidget.h"
#include "CommandConsole.h"
#include "ToolBar.h"
#include "MainWindow.h"
#include "FramelessWindow.h"
#include "BaseEditorPage.h"
#include <QCursor>
#include <QLabel>

void UI::UIManager::createLightEditorWindow(const ProjectData& data) {
    bool created = false;
    auto* window = windows_->create(data, &created);
    if (!window) { return; }
    if (!created) {
        window->show();
        window->raise();
        window->activateWindow();
        return;
    }

    connect(window, &FramelessWindow::saveRequested, this, [this, id = data.id]() { emit lightEditorSaveRequested(id); });
    connect(window, &FramelessWindow::saveAllRequested, this, [this, id = data.id]() { emit lightEditorSaveAllRequested(id); });
    connect(window, &LightEditorWindow::closeRequested, this, &UIManager::lightEditorCloseRequested);
    connect(window, &LightEditorWindow::highlightStateRequested, this, &UIManager::lightEditorHighlightStateRequested);
    // Closing a floating editor is equivalent to moving its document back
    // into the main tab bar. Explicit deletion still goes through deleteTabSlot().
    connect(window, &LightEditorWindow::windowClosed, this, [this, id = data.id]() {
        if (!shuttingDown_) { returnTabFromLight(id); }
        else { removeLightEditorWindow(id); }
    });
    installEditorIntegrations(window->getEditorPage());
    if (auto* page = qobject_cast<LightEditorPage*>(window->getEditorPage())) {
        if (auto* top = page->getTopBar()) {
            if (mainWindow_) { window->setSettingsWidget(mainWindow_->getSettingsWidget()); }
            connect(top, &TopBarLightEditor::returnLightEditorWindowTriggered,
                    this, [this, id = data.id]() { returnTabFromLight(id); });
        }
        if (auto* console = page->getCommandConsole()) {
            connect(console, &CommandConsole::sentCommandTriggered, this,
                    [this, id = data.id](const QString& command) { emit sentCommandTriggered(id, command); });
        }
        if (auto* toolbar = page->getToolBar()) {
            connect(toolbar, &ToolBar::primitiveTriggered, this, [this, id = data.id](PrimitiveType type) { emit primitiveTriggered(id, type); });
            connect(toolbar, &ToolBar::constraintTriggered, this, [this, id = data.id](ConstraintType type) { emit constraintTriggered(id, type); });
            connect(toolbar, &ToolBar::toolsTriggered, this, [this, id = data.id](ToolsType type) { emit toolsTriggered(id, type); });
        }
    }
    if (mainWindow_) { mainWindow_->closeTabSlot(data.id); }
    window->move(QCursor::pos());
    window->show();
    window->raise();
    window->activateWindow();
}

void UI::UIManager::requestLightEditorHighlights(DocumentId id, const bool enabled) {
    if (auto* window = windows_->find(id)) { window->requestHighlights(enabled); }
}


void UI::UIManager::removeLightEditorWindow(DocumentId id) {
    auto* window = windows_->find(id);
    if (!window) { return; }
    window->disconnect(this);
    windows_->remove(id);
}


void UI::UIManager::returnTabFromLight(DocumentId id) {
    auto* window = windows_->find(id);
    if (!window || !documents_->contains(id)) { return; }

    const ProjectData project = window->projectData();
    documents_->upsert(project);
    addTabSlot(project);
    removeLightEditorWindow(id);
}

void UI::UIManager::shutdownFloatingWindows() {
    if (shuttingDown_) { return; }
    shuttingDown_ = true;

    // Do not return tabs while the application is shutting down. Disconnect
    // callbacks before destroying windows to avoid re-entrant close handling.
    for (auto* window : windows_->all()) {
        if (window) { window->disconnect(this); }
    }
    windows_->clear();
}


