#include "EditorPage.h"

#include <QEvent>
#include <QDebug>
#include <QFileDialog>
#include <QStandardPaths>
#include <QGuiApplication>
#include <QIcon>
#include <QPushButton>
#include <QScreen>
#include <QStackedWidget>
#include <QTimer>
#include <QVBoxLayout>

#include "ContainerWidget.h"
#include "InputWidget.h"
#include "PathInputWidget.h"
#include "SideMenu.h"
#include "TabBar.h"
#include "ToolBar.h"
#include "ToolTypes.h"
#include "TopBarEditor.h"


namespace {
    constexpr int MARGIN = 0;
    constexpr int SPACING = 0;
} // namespace


UI::EditorPage::EditorPage(QWidget *parent)
    : BaseEditorPage(parent) {
    setObjectName("ProjectPage");

    initUI();
    setupConnections();
}


qint64 UI::EditorPage::getActiveTabId() const {
    return tabBar_->getActiveTabId();
}


void UI::EditorPage::setActiveTabId(qint64 id) {
    tabBar_->setActiveTabId(id);
}


UI::TabBar* UI::EditorPage::getTabBar() const { return tabBar_; }
UI::TopBarEditor* UI::EditorPage::getTopBar() const { return topBar_; }


void UI::EditorPage::initUI() {
    initBaseEditorPage();
    createTopBar();
    createSideColumns();
    createCenterColumn();
    createWorkspace();
    createSideContainers();
    assembleLayout();
    updatePageSlot();
}


void UI::EditorPage::setupConnections() {
    connect(tabBar_, &TabBar::setActiveTabTriggered, this, [this](const qint64 id) {
        setActiveID(id);
    });
    connect(tabBar_, &TabBar::allTabsCloseTriggered, this, &EditorPage::updatePageSlot);

    connect(infoButton_, &QPushButton::clicked, this, &EditorPage::openInformationPanel);
    connect(messengerButton_, &QPushButton::clicked, this, &EditorPage::openMessengerPanel);

    connect(topBar_, &TopBarEditor::projectTriggered,
            this, &EditorPage::onProjectAction);
}


void UI::EditorPage::onProjectAction(const UI::projectMenuType p) {
    switch (p) {
        case UI::projectMenuType::createFile:
            break;
        case UI::projectMenuType::openFile:
            openFileSlot();
            break;
        case UI::projectMenuType::exportFile:
            break;
        case UI::projectMenuType::scriptFile:
            onOpenScriptSlot();
            break;
        case UI::projectMenuType::saveFile:
            break;
        case UI::projectMenuType::saveAll:
            break;
        default: break;
    }
}


void UI::EditorPage::createTopBar() {
    topBar_ = new TopBarEditor(this);
    mainLayout_->insertWidget(0, topBar_);
}


void UI::EditorPage::createSideColumns() {
    leftColumn_ = new SideMenu(mainArea_);
    rightColumn_ = new SideMenu(mainArea_);
}


void UI::EditorPage::createCenterColumn() {
    centerWidget_ = new QWidget(mainArea_);

    centerLayout_ = new QVBoxLayout(centerWidget_);
    centerLayout_->setContentsMargins(MARGIN, MARGIN, MARGIN, MARGIN);
    centerLayout_->setSpacing(SPACING);

    tabBar_ = new TabBar(centerWidget_);
    centerStack_ = new QStackedWidget(centerWidget_);

    centerLayout_->addWidget(tabBar_);
    centerLayout_->addWidget(centerStack_, 1);
}


void UI::EditorPage::createWorkspace() {
    workspacePage_ = createWorkspacePage(centerStack_);
    centerStack_->addWidget(workspacePage_);

    topBar_->setTabBar(tabBar_);
    topBar_->setLeftMenu(leftColumn_);
    topBar_->setRightMenu(rightColumn_);
    topBar_->setConsole(consoleWrapper_);
}


void UI::EditorPage::createSideContainers() {
    infoContainer_ = new ContainerWidget(ContainerType::Side, Qt::Vertical);
    infoButton_ = infoContainer_->addButton(QIcon(":/Assets/icons/panel/info.png"));
    infoButton_->setObjectName("InfoButton");

    messengerContainer_ = new ContainerWidget(ContainerType::Side, Qt::Vertical);
    messengerButton_ = messengerContainer_->addButton(QIcon(":/Assets/icons/panel/message.png"));
    messengerButton_->setObjectName("MesButton");

    leftColumn_->addContainer(infoContainer_);
    leftColumn_->addContainer(messengerContainer_);
}


void UI::EditorPage::assembleLayout() const {
    rootLayout_->addWidget(leftColumn_);
    rootLayout_->addWidget(centerWidget_, 1);
    rootLayout_->addWidget(rightColumn_);

    leftColumn_->show();
    rightColumn_->show();
}


void UI::EditorPage::updatePageSlot() {
    if (tabBar_->isEmptyTab()) {
        toolBar_->hideAllElements();
        topBar_->setConsoleButtonEnabled(false);
        return;
    }

    centerStack_->setCurrentWidget(workspacePage_);
    toolBar_->showAllElements();
    topBar_->setConsoleButtonEnabled(true);
}


void UI::EditorPage::openInformationPanel() const {
    if (infoContainer_->currentSlot() == leftColumn_->slotWidget()) {
        leftColumn_->openInfPanel();
    } else {
        rightColumn_->openInfPanel();
    }
}


void UI::EditorPage::openMessengerPanel() const {
    if (messengerContainer_->currentSlot() == leftColumn_->slotWidget()) {
        leftColumn_->openMesPanel();
    } else {
        rightColumn_->openMesPanel();
    }
}


void UI::EditorPage::onOpenScriptSlot() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open script"), base,
        tr("Text files (*.txt);;All files (*)"));
    if (!path.isEmpty()) {
        qDebug() << "[UI] script selected:" << path;
        emit scriptTriggered(path);
    } else {
        qDebug() << "[UI] script selection cancelled";
    }
}


void UI::EditorPage::openFileSlot() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Open file"), base,
        tr("OurPaint files (*.ourp);;All files (*)"));
    if (!path.isEmpty()) {
        qDebug() << "[UI] project selected:" << path;
        emit openFileTriggered(path);
    } else {
        qDebug() << "[UI] project selection cancelled";
    }
}


void UI::EditorPage::onAddTabSlot(const ProjectData& data) {
    tabBar_->addTabSlot(data);
    updatePageSlot();
}


void UI::EditorPage::onCloseTabSlot(const qint64 id) {
    tabBar_->closeTabSlot(id);
    updatePageSlot();
}


void UI::EditorPage::onDeleteTabSlot(const qint64 id) {
    tabBar_->deleteTabSlot(id);
    updatePageSlot();
}


void UI::EditorPage::onRenameTabSlot(ProjectData& data) const {
    tabBar_->renameTab(data);
}


void UI::EditorPage::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    BaseEditorPage::changeEvent(e);
}


void UI::EditorPage::translate() const {
    if (infoButton_) {
        infoButton_->setToolTip(UI::EditorPage::tr("Information menu"));
    }
    if (messengerButton_) {
        messengerButton_->setToolTip(tr("Messenger"));
    }
}
