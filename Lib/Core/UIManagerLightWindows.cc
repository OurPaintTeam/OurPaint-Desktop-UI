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

#include "PainterWidget.h"

void UI::UIManager::createLightEditorWindow(const ProjectData& data, QOpenGLWidget *render) {
    if (!render) { return ; }
    const auto *window = createLightEditorWindowInternal(data, nullptr);
    if (!window) { return ; }

    const auto *page = window->getEditorPage();
    if (!page) { return ; }
    const auto *painter = page->getPainterWidget();
    if (!painter) { return ; }
    painter->setQOpenGLRender(render);
}

void UI::UIManager::createLightEditorWindow(const ProjectData& data, QWindow *windowRender) {
    createLightEditorWindowInternal(data, windowRender);
}


UI::LightEditorWindow* UI::UIManager::createLightEditorWindowInternal(
        const ProjectData& data, QWindow *windowRender) {

    if (!windows_) { return nullptr; }

    bool created = false;
    auto *window = windows_->create(data, &created);
    if (!window) { return nullptr; }

    if (!created) {
        window->show();
        window->raise();
        window->activateWindow();
        return window;
    }

    if (windowRender) {
        if (const auto *page = window->getEditorPage()) {
            page->setQWindowRender(windowRender);
        }
    }

    connectLightEditorSignals(window, data.id);

    if (mainWindow_) { mainWindow_->closeTabSlot(data.id); }

    window->move(QCursor::pos());
    window->show();
    window->raise();
    window->activateWindow();
    return window;
}

void UI::UIManager::connectLightEditorSignals(LightEditorWindow* window, const DocumentId& id) {
    connect(window, &FramelessWindow::saveRequested,
            this, [this, id]() { emit saveDocumentTriggered(id); });
    connect(window, &FramelessWindow::saveAllRequested,
            this, [this]() { emit saveAllDocumentsTriggered(); });
    connect(window, &LightEditorWindow::closeRequested, this, [this, id]() {
        if (!shuttingDown_) {
            returnTabFromLight(id);
        } else {
            removeLightEditorWindow(id);
        }
    });

    const auto *page = qobject_cast<LightEditorPage*>(window->getEditorPage());
    if (!page) { return; }

    if (const auto *top = page->getTopBar()) {
        if (mainWindow_) { window->setSettingsWidget(mainWindow_->getSettingsWidget()); }
        connect(top, &TopBarLightEditor::returnLightEditorWindowTriggered,
                this, [this, id]() { returnTabFromLight(id); });
    }
    if (auto *console = page->getCommandConsole()) {
        connect(console, &CommandConsole::sentCommandTriggered,
                this, [this, id](const QString& command) { emit sentCommandTriggered(id, command); });
    }
    if (auto *toolbar = page->getToolBar()) {
        connect(toolbar, &ToolBar::primitiveTriggered,
                this, [this, id](PrimitiveType type) { emit primitiveTriggered(id, type); });
        connect(toolbar, &ToolBar::constraintTriggered,
                this, [this, id](ConstraintType type) { emit constraintTriggered(id, type); });
        connect(toolbar, &ToolBar::toolsTriggered,
                this, [this, id](ToolsType type) { emit toolsTriggered(id, type); });
    }
}


void UI::UIManager::removeLightEditorWindow(DocumentId id) {
    auto *window = windows_->find(id);
    if (!window) { return; }
    window->disconnect(this);
    windows_->remove(id);
    emit removeLightEditorWindow(id);
}


void UI::UIManager::returnTabFromLight(DocumentId id) {
    auto *window = windows_->find(id);
    if (!window || !documents_->contains(id)) { return; }
    removeLightEditorWindow(id);
    emit lightEditorReturnedToTab(id);
}


void UI::UIManager::shutdownFloatingWindows() {
    if (shuttingDown_) { return; }
    shuttingDown_ = true;

    // Do not return tabs while the application is shutting down. Disconnect
    // callbacks before destroying windows to avoid re-entrant close handling.
    for (auto *window: windows_->all()) {
        if (window) { window->disconnect(this); }
    }
    windows_->clear();
}
