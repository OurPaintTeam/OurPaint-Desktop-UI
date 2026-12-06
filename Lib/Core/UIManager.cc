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


UI::UIManager::UIManager(QObject* parent)
    : QObject(parent), documents_(new DocumentRegistry), windows_(new WindowManager) {}

UI::UIManager::~UIManager() {
    for (auto* window : windows_->all()) {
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
UI::CommandConsole* UI::UIManager::commandConsoleMainWindow() const {
    return mainWindow_ ? mainWindow_->getConsole() : nullptr;
}

UI::CommandConsole* UI::UIManager::commandConsoleLightWindow(const DocumentId& id) const {
    const auto* window = windows_->find(id);

    if (!window) {
        return nullptr;
    }

    const auto* page = window->getEditorPage();

    return page ? page->getCommandConsole() : nullptr;
}

UI::SettingsWidget* UI::UIManager::settingsWidget() const {
    return mainWindow_ ? mainWindow_->getSettingsWidget() : nullptr;
}


void UI::UIManager::setDOF(const int value) const {
    if (!mainWindow_ || !mainWindow_->getEditorPage()) {
        return;
    }

    if (auto* toolbar = mainWindow_->getEditorPage()->getToolBar()) {
        toolbar->setDOF(value);
    }
}

void UI::UIManager::setDOF(const int value, const DocumentId id) const {
    if (!windows_) {
        return;
    }

    const auto* window = windows_->find(id);

    if (!window || !window->getEditorPage()) {
        return;
    }

    if (auto* toolbar = window->getEditorPage()->getToolBar()) {
        toolbar->setDOF(value);
    }
}


UI::PainterWidget* UI::UIManager::paintWidgetMainWindow() const {
    return mainWindow_ ? mainWindow_->getPainterWidget() : nullptr;
}

UI::PainterWidget* UI::UIManager::paintWidgetLightWindow(const DocumentId& id) const {
    const auto* window = windows_->find(id);

    if (!window) {
        return nullptr;
    }

    auto* page = window->getEditorPage();

    return page ? page->getPainterWidget() : nullptr;
}


void UI::UIManager::ensureMainWindow() {
    if (mainWindow_) { return; }
    mainWindow_ = new MainWindow;
    mainWindow_->setAttribute(Qt::WA_DeleteOnClose, false);
    connectMainWindowSignals();
    installEditorIntegrations(qobject_cast<BaseEditorPage*>(mainWindow_->getEditorPage()));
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
    if (!mainWindow_->isVisible()) { mainWindow_->show(); }
    if (mainWindow_->isMinimized()) { mainWindow_->showNormal(); }
    mainWindow_->raise();
    mainWindow_->activateWindow();
}

void UI::UIManager::showEditorWindow(const ProjectData& data) { addTabSlot(data); }

void UI::UIManager::showLightEditorWindow(const ProjectData& data) {
    // Floating editors share the main window's single SettingsWidget.
    // Ensure its owner exists before constructing a floating editor.
    ensureMainWindow();
    documents_->upsert(data);
    createLightEditorWindow(data);
}
void UI::UIManager::requestOpenFilePath(const QString& path) {
    if (!path.trimmed().isEmpty()) {
        emit openFileTriggered(QFileInfo(path).absoluteFilePath());
    }
}
void UI::UIManager::requestCreateFile(const QString& name) { emit createFileTriggered(name); }

void UI::UIManager::setStartPageFiles(const QVector<ProjectData>& files) {
    ensureMainWindow();
    mainWindow_->setFilesList(files);
    documents_->replace(files);
}

void UI::UIManager::setActiveTab(DocumentId id) { if (mainWindow_) { mainWindow_->setActiveTabId(id); mainWindow_->showEditorPage(); } }
qint64 UI::UIManager::getActiveTabId() const { return mainWindow_ ? mainWindow_->getActiveTabId() : -1; }
void UI::UIManager::closeTabSlot(DocumentId id) { if (mainWindow_) { mainWindow_->closeTabSlot(id); } }
void UI::UIManager::deleteTabSlot(DocumentId id) { if (mainWindow_) { mainWindow_->deleteTabSlot(id); } documents_->remove(id); removeLightEditorWindow(id); }
void UI::UIManager::renameTabSlot(ProjectData& data) { documents_->upsert(data); if (auto* light = windows_->find(data.id)) { light->setName(data.name); } if (mainWindow_) { mainWindow_->renameTabSlot(data.id, data.name); } }
void UI::UIManager::addNotification(DocumentId id, const QString& text) const { if (mainWindow_ && mainWindow_->getActiveTabId() == id) { mainWindow_->addNotification(text); } }
void UI::UIManager::addNotification(const QString& text) const { if (mainWindow_) { mainWindow_->addNotification(text); } }
void UI::UIManager::setRenderWindowFactory(std::function<QWindow*()> factory) {
    renderWindowFactory_ = std::move(factory);
    if (mainWindow_) { installRenderIntegration(qobject_cast<BaseEditorPage*>(mainWindow_->getEditorPage())); }
}

void UI::UIManager::setConsoleInputFactory(std::function<QLineEdit*()> factory) {
    consoleInputFactory_ = std::move(factory);
    if (mainWindow_) { installConsoleIntegration(qobject_cast<BaseEditorPage*>(mainWindow_->getEditorPage())); }
}

void UI::UIManager::installEditorIntegrations(BaseEditorPage* page) {
    installRenderIntegration(page);
    installConsoleIntegration(page);
}

void UI::UIManager::installRenderIntegration(BaseEditorPage* page) {
    if (page && renderWindowFactory_) { page->setQWindowRender(renderWindowFactory_()); }
}

void UI::UIManager::installConsoleIntegration(BaseEditorPage* page) {
    if (page && consoleInputFactory_) { page->setCommandConsoleEngine(consoleInputFactory_()); }
}

void UI::UIManager::setActiveTool(ToolsType t) const { if (mainWindow_) { mainWindow_->setActiveTool(t); } }
void UI::UIManager::setActiveTool(PrimitiveType t) const { if (mainWindow_) { mainWindow_->setActiveTool(t); } }
void UI::UIManager::setActiveTool(ConstraintType t) const { if (mainWindow_) { mainWindow_->setActiveTool(t); } }
void UI::UIManager::setHintConstraintTools(const QVector<ConstraintType>& v) const { if (mainWindow_ && mainWindow_->getEditorPage()) { mainWindow_->getEditorPage()->setHintConstraintTools(v); } }
void UI::UIManager::setHintTool(ToolsType t) const { if (mainWindow_) { mainWindow_->setHintTool(t); } }
void UI::UIManager::setHintTool(PrimitiveType t) const { if (mainWindow_) { mainWindow_->setHintTool(t); } }
void UI::UIManager::setHintTool(ConstraintType t) const { if (mainWindow_) { mainWindow_->setHintTool(t); } }
void UI::UIManager::setHintAllTools() const { if (mainWindow_) { mainWindow_->setHintAllTools(); } }
void UI::UIManager::setHintTools(const QVector<ToolsType>& tools) const { if (mainWindow_) { mainWindow_->setHintTools(tools); } }
void UI::UIManager::setHintTools(const QVector<PrimitiveType>& tools) const { if (mainWindow_) { mainWindow_->setHintTools(tools); } }
void UI::UIManager::setHintTools(const QVector<ConstraintType>& tools) const { if (mainWindow_) { mainWindow_->setHintTools(tools); } }
void UI::UIManager::takeOffHintConstraintTools() const { if (mainWindow_) { mainWindow_->takeOffHint(); } }

