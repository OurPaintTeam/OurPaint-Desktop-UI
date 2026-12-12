#include "MainWindow.h"
#include "StartPage.h"
#include "EditorPage.h"
#include "EditorWindow/TabBar.h"
#include "ToolBar.h"
#include "BaseEditorPage.h"
#include "PainterWidget.h"
#include "CommandConsole.h"
#include "SettingsWidget.h"
#include "TopBarEditor.h"
#include <QCloseEvent>
#include <QFileInfo>
#include <QVBoxLayout>


UI::MainWindow::MainWindow(QWidget *parent)
    : BaseEditorWindow(parent) {
    initUI();
}


void UI::MainWindow::initUI() {
    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    stack_ = new QStackedWidget(central);
    layout->addWidget(stack_);
    setCentralWidget(central);

    startPage_ = new StartPage(stack_);
    editorPageWidget_ = new EditorPage(stack_);
    editorPage_ = editorPageWidget_;

    stack_->addWidget(startPage_);
    stack_->addWidget(editorPageWidget_);
    stack_->setCurrentWidget(startPage_);

    // One settings instance is owned by MainWindow and shared by all editor toolbars.
    settingsWidget_ = new SettingsWidget(this);
    settingsWidget_->setWindowFlag(Qt::Tool, true);
    settingsWidget_->hide();
    if (editorPageWidget_ && editorPageWidget_->getTopBar()) {
        editorPageWidget_->getTopBar()->setSettingsWidget(settingsWidget_);
    }

    if (startPage_) {
        connect(startPage_, &StartPage::openFileTriggered, this, [this](const QString& path) {
            emit openFileTriggered(QFileInfo(path).absoluteFilePath());
        });
    }
    if (editorPageWidget_) {

        connect(editorPageWidget_, &EditorPage::openFileTriggered, this, [this](const QString& path) {
            emit openFileTriggered(QFileInfo(path).absoluteFilePath());
        });
        if (auto *tabs = editorPageWidget_->getTabBar()) {
            connect(tabs, &TabBar::createTabTriggered, this, &MainWindow::createFileFromTabTriggered);
            connect(tabs, &TabBar::setActiveTabTriggered, this, &MainWindow::activeTabTriggered);
            connect(tabs, &TabBar::closeTabTriggered, this, &MainWindow::closeTabTriggered);
            connect(tabs, &TabBar::removeTabTriggered, this, &MainWindow::deleteTabTriggered);
            connect(tabs, &TabBar::renameTabTriggered, this, &MainWindow::renameTabTriggered);
        }
        if (auto *toolbar = editorPageWidget_->getToolBar()) {
            connect(toolbar, &ToolBar::primitiveTriggered, this, [this](PrimitiveType t) {
                emit primitiveToolTriggered(getActiveTabId(), t);
            });
            connect(toolbar, &ToolBar::constraintTriggered, this, [this](ConstraintType t) {
                emit constraintToolTriggered(getActiveTabId(), t);
            });
            connect(toolbar, &ToolBar::toolsTriggered, this, [this](ToolsType t) {
                emit toolTriggered(getActiveTabId(), t);
            });

            connect(editorPageWidget_->getTabBar(), &TabBar::allTabsCloseTriggered, this, [this]() {
                showStartPage();
            });
        }
    }

    // Application-level signal consumers connect directly to the originating widgets.
}


void UI::MainWindow::setNotificationsEnabled(const bool enable) {
    includeNotificationManager(enable);
}


void UI::MainWindow::setFilesList(const QVector<ProjectData>& files) const {
    if (startPage_) { startPage_->setFilesList(files); }
}


void UI::MainWindow::addTabSlot(const ProjectData& data) const {
    if (!editorPageWidget_) {
        return;
    }
    ProjectData tabData = data;
    editorPageWidget_->onAddTabSlot(tabData);
}


void UI::MainWindow::closeTabSlot(const qint64 id) const {
    if (editorPageWidget_) { editorPageWidget_->onCloseTabSlot(id); }
}


void UI::MainWindow::deleteTabSlot(const qint64 id) const {
    if (editorPageWidget_) { editorPageWidget_->onDeleteTabSlot(id); }
}


void UI::MainWindow::renameTabSlot(const qint64 id, const QString& newName) const {
    if (editorPageWidget_) {
        ProjectData data;
        data.id = id;
        data.name = newName;
        editorPageWidget_->onRenameTabSlot(data);
    }
}


void UI::MainWindow::showStartPage() {
    if (stack_ && startPage_) { stack_->setCurrentWidget(startPage_); }
}


void UI::MainWindow::showEditorPage() {
    if (stack_ && editorPageWidget_) { stack_->setCurrentWidget(editorPageWidget_); }
}


UI::DocumentId UI::MainWindow::getActiveTabId() const {
    return editorPageWidget_ ? editorPageWidget_->getActiveTabId() : -1;
}


void UI::MainWindow::setActiveTabId(qint64 id) {
    if (editorPageWidget_) { editorPageWidget_->setActiveTabId(id); }
}


void UI::MainWindow::setActiveTool(ToolsType t) const {
    if (editorPageWidget_) { editorPageWidget_->setActiveTool(t); }
}


void UI::MainWindow::setActiveTool(PrimitiveType t) const {
    if (editorPageWidget_) { editorPageWidget_->setActiveTool(t); }
}


void UI::MainWindow::setActiveTool(ConstraintType t) const {
    if (editorPageWidget_) { editorPageWidget_->setActiveTool(t); }
}


void UI::MainWindow::setHintTool(ToolsType t) const { if (editorPageWidget_) { editorPageWidget_->setHintTool(t); } }


void UI::MainWindow::setHintTool(PrimitiveType t) const {
    if (editorPageWidget_) { editorPageWidget_->setHintTool(t); }
}


void UI::MainWindow::setHintTool(ConstraintType t) const {
    if (editorPageWidget_) { editorPageWidget_->setHintTool(t); }
}


void UI::MainWindow::setHintTools(const QVector<ToolsType>& tools) const {
    if (editorPageWidget_) { editorPageWidget_->setHintTools(tools); }
}


void UI::MainWindow::setHintTools(const QVector<PrimitiveType>& tools) const {
    if (editorPageWidget_) { editorPageWidget_->setHintTools(tools); }
}


void UI::MainWindow::setHintTools(const QVector<ConstraintType>& tools) const {
    if (editorPageWidget_) { editorPageWidget_->setHintTools(tools); }
}


void UI::MainWindow::setHintAllTools() const { if (editorPageWidget_) { editorPageWidget_->setHintAllTools(); } }
void UI::MainWindow::clearToolHints() const { if (editorPageWidget_) { editorPageWidget_->takeOffHint(); } }


UI::PainterWidget* UI::MainWindow::getPainterWidget() const {
    return editorPageWidget_ ? editorPageWidget_->getPainterWidget() : nullptr;
}


UI::CommandConsole* UI::MainWindow::getConsole() const {
    return editorPageWidget_ ? editorPageWidget_->getCommandConsole() : nullptr;
}


UI::SettingsWidget* UI::MainWindow::getSettingsWidget() const { return settingsWidget_.data(); }


QWidget* UI::MainWindow::getRenderWidget() const {
    return editorPageWidget_ ? editorPageWidget_->getRenderWidget() : nullptr;
}


QLabel* UI::MainWindow::getStatisticsField() const {
    return editorPageWidget_ ? editorPageWidget_->getStatisticsField() : nullptr;
}


void UI::MainWindow::closeApplicationSlot() {
    close();
}


bool UI::MainWindow::isStartPageVisible() const {
    return stack_ && startPage_ && stack_->currentWidget() == startPage_;
}


bool UI::MainWindow::isEditorPageVisible() const {
    return stack_ && editorPageWidget_ && stack_->currentWidget() == editorPageWidget_;
}


QStackedWidget* UI::MainWindow::getStack() const { return stack_; }


UI::StartPage* UI::MainWindow::getStartPage() const { return startPage_; }


UI::EditorPage* UI::MainWindow::getEditorPage() const { return editorPageWidget_; }


void UI::MainWindow::closeEvent(QCloseEvent *event) {
    emit closeApplicationTriggered();
    if (event) { event->accept(); }
}
