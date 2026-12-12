#include "UIManager.h"
#include "MainWindow.h"
#include "LightEditorWindow.h"
#include "EditorPage.h"
#include "TopBarEditor.h"
#include "PainterWidget.h"
#include "BaseEditorPage.h"
#include "DocumentRegistry.h"
#include "WindowManager.h"
#include "SettingsWidget.h"
#include <QLineEdit>
#include <QWindow>
#include <QLabel>
#include <QFileInfo>
#include <utility>

#include "ToolBar.h"


UI::UIManager::UIManager(QObject *parent)
    : QObject(parent), documents_(new DocumentRegistry), windows_(new WindowManager) {
}


UI::UIManager::~UIManager() {
    for (auto *window: windows_->all()) {
        if (window) { window->disconnect(this); }
    }
    windows_->clear();
    if (mainWindow_) {
        mainWindow_->disconnect(this);
        delete mainWindow_.data();
        mainWindow_.clear();
    }
    delete windows_;
    windows_ = nullptr;
    delete documents_;
    documents_ = nullptr;
}


void UI::UIManager::setSettings(const UI::Settings& settings) const {
    if (auto *widget = mainWindow_ ? mainWindow_->getSettingsWidget() : nullptr) {
        widget->setSettings(settings);
    }
}


bool UI::UIManager::isActiveStartWindow() const {
    return mainWindow_ && mainWindow_->isStartPageVisible();
}


bool UI::UIManager::isActiveEditorWindow() const {
    return mainWindow_ && mainWindow_->isEditorPageVisible();
}


void UI::UIManager::setDOF(const int value) const {
    if (!mainWindow_ || !mainWindow_->getEditorPage()) {
        return;
    }

    if (auto *toolbar = mainWindow_->getEditorPage()->getToolBar()) {
        toolbar->setDOF(value);
    }
}


void UI::UIManager::setDOF(const int value, const DocumentId id) const {
    if (!windows_) {
        return;
    }

    const auto *window = windows_->find(id);

    if (!window || !window->getEditorPage()) {
        return;
    }

    if (auto *toolbar = window->getEditorPage()->getToolBar()) {
        toolbar->setDOF(value);
    }
}


void UI::UIManager::ensureMainWindow() {
    if (mainWindow_) {
        return;
    }
    mainWindow_ = new MainWindow;
    mainWindow_->setAttribute(Qt::WA_DeleteOnClose, false);
    connectMainWindowSignals();
}


void UI::UIManager::showStartWindow() {
    ensureMainWindow();
    mainWindow_->showStartPage();
    mainWindow_->show();
    mainWindow_->raise();
    mainWindow_->activateWindow();
}


void UI::UIManager::addTabSlot(const ProjectData& data) {
    ensureMainWindow();
    documents_->upsert(data);
    mainWindow_->addTabSlot(data);
    mainWindow_->showEditorPage();
    if (!mainWindow_->isVisible()) {
        mainWindow_->show();
    }
    if (mainWindow_->isMinimized()) {
        mainWindow_->showNormal();
    }
    mainWindow_->raise();
    mainWindow_->activateWindow();
}


void UI::UIManager::showEditorWindow(const ProjectData& data, QWindow *window) {
    ensureMainWindow();
    if (window != nullptr) {
        mainWindow_->getEditorPage()->getRenderWidget()->setQWindowRender(window);
    }
    addTabSlot(data);
}


void UI::UIManager::showEditorWindow(const ProjectData& data, QOpenGLWidget *render) {
    ensureMainWindow();
    if (render) {
        mainWindow_->getEditorPage()->getRenderWidget()->setQOpenGLRender(render);
    }
    addTabSlot(data);
}


void UI::UIManager::showLightEditorWindow(const ProjectData& data, QWindow *window) {
    // Floating editors share the main window's single SettingsWidget.
    // Ensure its owner exists before constructing a floating editor.
    ensureMainWindow();
    documents_->upsert(data);
    createLightEditorWindow(data, window);
}


void UI::UIManager::showLightEditorWindow(const ProjectData& data, QOpenGLWidget *render) {
    // Floating editors share the main window's single SettingsWidget.
    // Ensure its owner exists before constructing a floating editor.
    if (!render) { return; }
    ensureMainWindow();
    documents_->upsert(data);
    createLightEditorWindow(data, render);
}


void UI::UIManager::setStartPageFiles(const QVector<ProjectData>& files) {
    ensureMainWindow();
    mainWindow_->setFilesList(files);
    documents_->replace(files);
}


void UI::UIManager::setActiveTab(DocumentId id) {
    if (mainWindow_) {
        mainWindow_->setActiveTabId(id);
        mainWindow_->showEditorPage();
    }
}


qint64 UI::UIManager::getActiveTabId() const { return mainWindow_ ? mainWindow_->getActiveTabId() : -1; }
void UI::UIManager::closeTabSlot(DocumentId id) { if (mainWindow_) { mainWindow_->closeTabSlot(id); } }


void UI::UIManager::deleteTabSlot(DocumentId id) {
    if (mainWindow_) { mainWindow_->deleteTabSlot(id); }
    documents_->remove(id);
    removeLightEditorWindow(id);
}


void UI::UIManager::renameTabSlot(ProjectData& data) const {
    documents_->upsert(data);
    if (auto *light = windows_->find(data.id)) { light->setName(data.name); }
    if (mainWindow_) { mainWindow_->renameTabSlot(data.id, data.name); }
}


void UI::UIManager::addNotification(DocumentId id, const QString& text) const {
    if (mainWindow_ && mainWindow_->getActiveTabId() == id) { mainWindow_->addNotification(text); }
}


void UI::UIManager::addNotification(const QString& text) const {
    if (mainWindow_) { mainWindow_->addNotification(text); }
}


void UI::UIManager::setRenderWindow(QWindow *window, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) {
            if (windows_) {
                mainWindow_->getEditorPage()->getRenderWidget()->setQWindowRender(window);
            }
        }
        return;
    }

    if (auto *page = editorPageFor(id)) {
        page->getRenderWidget()->setQWindowRender(window);
    }
}


UI::BaseEditorPage* UI::UIManager::editorPageFor(const DocumentId id) const {
    if (id < 0) {
        return mainWindow_ ? mainWindow_->getEditorPage() : nullptr;
    }
    if (!windows_) {
        return nullptr;
    }
    if (const auto *window = windows_->find(id)) {
        return window->getEditorPage();
    }
    return nullptr;
}


void UI::UIManager::setActiveTool(const ToolsType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setActiveTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) { page->setActiveTool(t); }
}


void UI::UIManager::setActiveTool(const PrimitiveType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setActiveTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setActiveTool(t);
}


void UI::UIManager::setActiveTool(const ConstraintType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setActiveTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setActiveTool(t);
}


void UI::UIManager::setHintConstraintTools(const QVector<ConstraintType>& v, const DocumentId id) const {
    if (auto *page = editorPageFor(id)) { page->setHintConstraintTools(v); }
}


void UI::UIManager::setHintTool(const ToolsType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTool(t);
}


void UI::UIManager::setHintTool(const PrimitiveType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTool(t);
}


void UI::UIManager::setHintTool(const ConstraintType t, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTool(t); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTool(t);
}


void UI::UIManager::setHintAllTools(const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintAllTools(); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintAllTools();
}


void UI::UIManager::setHintTools(const QVector<ToolsType>& tools, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTools(tools); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTools(tools);
}


void UI::UIManager::setHintTools(const QVector<PrimitiveType>& tools, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTools(tools); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTools(tools);
}


void UI::UIManager::setHintTools(const QVector<ConstraintType>& tools, const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) { mainWindow_->setHintTools(tools); }
        return;
    }
    if (auto *page = editorPageFor(id)) page->setHintTools(tools);
}


void UI::UIManager::takeOffHintConstraintTools(const DocumentId id) const {
    if (id < 0) {
        if (mainWindow_) mainWindow_->takeOffHint();
        return;
    }
    if (auto *page = editorPageFor(id)) { page->takeOffHint(); }
}
