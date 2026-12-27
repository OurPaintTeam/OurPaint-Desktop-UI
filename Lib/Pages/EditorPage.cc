#include "EditorPage.h"

#include <QAbstractAnimation>
#include <QAction>
#include <QEasingCurve>
#include <QPropertyAnimation>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/TabMetrics.h"
#include "../Appearance/Metrics/TimingMetrics.h"
#include "../Appearance/Metrics/ToolMetrics.h"
#include "../Appearance/Metrics/WorkspaceMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Widgets/Editor/DocumentTabWidget.h"
#include "../Widgets/Editor/TabPanelWidget.h"
#include "../Widgets/Editor/ToolNavigationWidget.h"
#include "../Widgets/Editor/ToolsWidget.h"
#include "../Widgets/Panels/AboutApplicationPanel.h"
#include "../Widgets/Panels/BaseFramelessPanel.h"
#include "../Widgets/Panels/ConsolePanel.h"
#include "../Widgets/Panels/ConstructionTreePanel.h"
#include "../Widgets/Panels/SettingsPanel.h"
#include "../Windows/Chrome/EditorTopBar.h"

UI::EditorPage::EditorPage(ActionSystem& actions, QWidget* parent) : BaseEditorPage(WidgetName::EditorPage, parent), actionSystem_(&actions) {
    disableToolShortcuts();

    editorTopBar_ = new EditorTopBar(*actionSystem_, this);
    connect(editorTopBar_, &EditorTopBar::recentFilesHovered, this, &EditorPage::recentFilesHovered);
    setWindowTitleBar(editorTopBar_);

    actionSystem_->activateDocument(0);
    documentTabs_ = new TabPanelWidget(this);
    addWorkspaceHeaderWidget(documentTabs_);
    connect(documentTabs_, &TabPanelWidget::documentRenameRequested, this,
            [this](const DocumentID documentId, const QString& name) { actionSystem_->renameDocument(documentId, name); });
    connect(documentTabs_, &TabPanelWidget::documentCreationRequested, this,
            [this](const QString& name) { actionSystem_->dispatch({ActionId::CreateDocument, name}); });
    connect(documentTabs_, &TabPanelWidget::documentCloseRequested, this,
            [this](const DocumentID documentId) { actionSystem_->dispatch({ActionId::CloseDocument, documentId}); });
    connect(documentTabs_, &TabPanelWidget::documentDeleteRequested, this,
            [this](const DocumentID documentId) { actionSystem_->dispatch({ActionId::DeleteDocument, documentId}); });
#ifndef OURPAINT_WASM
    connect(documentTabs_, &TabPanelWidget::documentDetachRequested, this,
            [this](const DocumentID documentId) { actionSystem_->dispatch({ActionId::DetachDocument, documentId}); });
#endif
    connect(documentTabs_, &TabPanelWidget::documentTabsEmpty, this, &EditorPage::documentTabsEmpty);
    connect(documentTabs_, &TabPanelWidget::activeTabChanged, this, [this](DocumentTabWidget* tab) {
        const DocumentID documentId = tab ? tab->document().id : 0;
        consolePanel_->setActiveTabName(tab ? tab->title() : QString());
        actionSystem_->activateDocument(documentId);
        emit activeDocumentChanged(documentId);
    });

    settingsPanel_ = new SettingsPanel(this);
    connect(settingsPanel_, &SettingsPanel::settingChanged, this, [this](const SettingsCategory category, const SettingsField field, const QVariant& value) {
        actionSystem_->dispatch({ActionId::UpdateSettings, SettingsChangePayload{category, field, value}});
    });
    constructionTreePanel_ = new ConstructionTreePanel(this);
    consolePanel_ = new ConsolePanel(this);
    connect(consolePanel_, &ConsolePanel::commandEntered, this, [this](const QString& command) { emit consoleCommandEntered(activeDocumentId(), command); });
    aboutApplicationPanel_ = new AboutApplicationPanel(this);

    toolNavigation_ = new ToolNavigationWidget(this);
    toolNavigation_->setFixedHeight(Metrics::Tools::TOOL_NAVIGATION_HEIGHT);
    addWorkspaceControl(toolNavigation_, 0);

    documentTabsAnimation_ = new QPropertyAnimation(documentTabs_, "collapseHeight", this);
    connect(documentTabsAnimation_, &QPropertyAnimation::finished, this, [this]() {
        if (!documentTabsExpanded_) {
            documentTabs_->hide();
            toolNavigation_->setDocumentTabsPanelVisible(false);
        }
        documentTabs_->restoreExpandedHeightConstraints();
    });

    toolsWidget_ = new ToolsWidget(this);
    toolsWidget_->setFixedHeight(Metrics::Tools::TOOLS_BAR_HEIGHT);
    addWorkspaceControl(toolsWidget_, Metrics::Workspace::WORKSPACE_CONTROL_HORIZONTAL_INSET);
    connect(toolsWidget_, &ToolsWidget::toolActivated, this,
            [this](const SketchAction& action) { actionSystem_->dispatch({ActionId::ActivateSketchAction, action}); });
    connect(toolsWidget_, &ToolsWidget::snapToolToggled, this, [this](const SnapTool option, const bool enabled) {
        const ActionId action = actionIdFor(option);
        actionSystem_->setActive(action, enabled);
        actionSystem_->dispatch({action, enabled});
    });
    connect(toolNavigation_, &ToolNavigationWidget::pageRequested, toolsWidget_, &ToolsWidget::setStackPage);
    connect(toolsWidget_, &ToolsWidget::stackPageChanged, toolNavigation_, &ToolNavigationWidget::setCurrentPage);
    connect(toolsWidget_, &ToolsWidget::stackPageChanged, this, [this](const ToolStackPage) { updateShortcutContext(); });

    for (const SnapTool option : SNAP_TOOLS) {
        setSnapToolActive(option, true);
        if (auto* action = actionSystem_->action(actionIdFor(option))) {
            const auto updateButton = [this, option](bool enabled) { toolsWidget_->setSnapToolEnabled(option, enabled); };
            connect(action, &QAction::enabledChanged, this, updateButton);
            updateButton(action->isEnabled());
        }
    }
}

void UI::EditorPage::showEvent(QShowEvent* event) {
    BaseEditorPage::showEvent(event);
    updateShortcutContext();
}

void UI::EditorPage::hideEvent(QHideEvent* event) {
    disableToolShortcuts();
    BaseEditorPage::hideEvent(event);
}

bool UI::EditorPage::handleLocalAction(const ActionRequest& request) {
    switch (request.id) {
        case ActionId::OpenFileMenu:
            editorTopBar_->showFileMenu();
            return true;
        case ActionId::OpenAboutMenu:
            editorTopBar_->showAboutMenu();
            return true;
        case ActionId::ShowAboutApplication:
            updatePanel(EditorPanel::AboutApplication, std::nullopt);
            return true;
        case ActionId::ToggleDocumentTabs:
            updatePanel(EditorPanel::DocumentTabs, std::nullopt);
            return true;
        case ActionId::ToggleConsole:
            updatePanel(EditorPanel::Console, std::nullopt);
            return true;
        case ActionId::ToggleConstructionTree:
            updatePanel(EditorPanel::ConstructionTree, std::nullopt);
            return true;
        case ActionId::ToggleSettings:
            updatePanel(EditorPanel::Settings, std::nullopt);
            return true;
        default:
            return false;
    }
}

void UI::EditorPage::setRecentFiles(const QStringList& fullPaths) { editorTopBar_->setRecentFiles(fullPaths); }

void UI::EditorPage::setDocumentTabsVisible(const bool visible) {
    if (documentTabsExpanded_ == visible) {
        return;
    }
    const bool animationRunning = documentTabsAnimation_->state() == QAbstractAnimation::Running;
    const int currentHeight =
        animationRunning ? documentTabs_->collapseHeight() : (documentTabsExpanded_ ? documentTabs_->height() : Metrics::Geometry::ZERO_SIZE);
    documentTabsAnimation_->stop();

    documentTabsExpanded_ = visible;
    documentTabs_->setCollapseHeight(currentHeight);
    if (visible) {
        documentTabs_->show();
        toolNavigation_->setDocumentTabsPanelVisible(true);
    }

    documentTabsAnimation_->setDuration(visible ? Metrics::Timing::DOCUMENT_TABS_EXPAND_ANIMATION_MS : Metrics::Timing::DOCUMENT_TABS_COLLAPSE_ANIMATION_MS);
    documentTabsAnimation_->setEasingCurve(visible ? QEasingCurve::OutCubic : QEasingCurve::InCubic);
    documentTabsAnimation_->setStartValue(currentHeight);
    documentTabsAnimation_->setEndValue(visible ? Metrics::Tabs::DOCUMENT_TABS_HEIGHT : Metrics::Geometry::ZERO_SIZE);
    documentTabsAnimation_->start();
}

void UI::EditorPage::setPanelVisible(BaseFramelessPanel* panel, std::optional<bool> visible, const int rightOffset, const int topOffset) {
    if (!panel) {
        return;
    }
    if (!visible.value_or(panel->isHidden())) {
        panel->hide();
        return;
    }
    if (!panel->property("uiInitialPositionSet").toBool()) {
        const int x = qMax(Metrics::Geometry::ZERO_COORDINATE, width() - panel->width() - rightOffset);
        panel->move(mapToGlobal(QPoint(x, topOffset)));
        panel->setProperty("uiInitialPositionSet", true);
    }
    panel->show();
    panel->raise();
    panel->activateWindow();
}

void UI::EditorPage::openDocument(const DocumentInfo& document) { documentTabs_->addDocumentTab(document); }

void UI::EditorPage::finishConsoleSubmission(const QString& error) { consolePanel_->finishSubmission(error); }

UI::DocumentInfo UI::EditorPage::activeDocument() const {
    const auto* tab = documentTabs_->activeTab();
    return tab ? tab->document() : DocumentInfo{};
}

UI::DocumentID UI::EditorPage::activeDocumentId() const {
    const auto* tab = documentTabs_->activeTab();
    return tab ? tab->document().id : 0;
}

bool UI::EditorPage::activateDocumentTab(const DocumentID documentId) { return documentTabs_->activateDocumentTab(documentId); }

void UI::EditorPage::createDocumentTab(const DocumentInfo& document) { documentTabs_->createDocumentTab(document); }

void UI::EditorPage::updateDocumentTabInfo(const DocumentInfo& document) {
    documentTabs_->updateDocumentTabInfo(document);
    const auto* activeTab = documentTabs_->activeTab();
    if (activeTab && activeTab->document().id == document.id) {
        consolePanel_->setActiveTabName(activeTab->title());
    }
}

void UI::EditorPage::renameDocumentTab(const DocumentID documentId, const QString& newName) {
    documentTabs_->renameDocumentTab(documentId, newName);
    const auto* activeTab = documentTabs_->activeTab();
    if (activeTab && activeTab->document().id == documentId) {
        consolePanel_->setActiveTabName(activeTab->title());
    }
}

void UI::EditorPage::closeDocumentTab(const DocumentID documentId) {
    actionSystem_->forgetDocument(documentId);
    documentTabs_->closeDocumentTab(documentId);
}

void UI::EditorPage::setConstructionTreeModel(QAbstractItemModel* model) { constructionTreePanel_->setModel(model); }

void UI::EditorPage::setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, const bool visible) {
    toolsWidget_->setConstraintButtonsVisible(constraints, visible);
}

void UI::EditorPage::setToolButtonsHighlighted(const QVector<SketchAction>& actions, const bool highlighted) {
    toolsWidget_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::EditorPage::setActionVisible(const ActionId actionId, const bool visible) {
    actionSystem_->setVisible(actionId, visible);
    editorTopBar_->setActionVisible(actionId, visible);
}

void UI::EditorPage::setMenuEnabled(const ActionId menuAction, const bool enabled) { editorTopBar_->setMenuEnabled(menuAction, enabled); }

void UI::EditorPage::setMenuVisible(const ActionId menuAction, const bool visible) { editorTopBar_->setMenuVisible(menuAction, visible); }

void UI::EditorPage::setEditorPanelVisible(const EditorPanel panel, const bool visible) { updatePanel(panel, visible); }

void UI::EditorPage::updatePanel(EditorPanel panel, std::optional<bool> visible) {
    switch (panel) {
        case EditorPanel::DocumentTabs:
            setDocumentTabsVisible(visible.value_or(!documentTabsExpanded_));
            break;
        case EditorPanel::Console:
            setPanelVisible(consolePanel_, visible, Metrics::Workspace::EDITOR_PANEL_CONSOLE_RIGHT_INSET, Metrics::Workspace::EDITOR_PANEL_CONSOLE_TOP_INSET);
            break;
        case EditorPanel::ConstructionTree:
            setPanelVisible(constructionTreePanel_, visible, Metrics::Workspace::EDITOR_PANEL_TREE_RIGHT_INSET,
                            Metrics::Workspace::EDITOR_PANEL_TREE_TOP_INSET);
            break;
        case EditorPanel::Settings:
            setPanelVisible(settingsPanel_, visible, Metrics::Workspace::EDITOR_PANEL_SETTINGS_RIGHT_INSET,
                            Metrics::Workspace::EDITOR_PANEL_SETTINGS_TOP_INSET);
            break;
        case EditorPanel::AboutApplication:
            setPanelVisible(aboutApplicationPanel_, visible, Metrics::Workspace::EDITOR_PANEL_ABOUT_RIGHT_INSET,
                            Metrics::Workspace::EDITOR_PANEL_ABOUT_TOP_INSET);
            break;
    }
}

void UI::EditorPage::setDocumentTabCreationEnabled(const bool enabled) { documentTabs_->setDocumentTabCreationEnabled(enabled); }

void UI::EditorPage::setDocumentTabCreationVisible(const bool visible) { documentTabs_->setDocumentTabCreationVisible(visible); }

void UI::EditorPage::setSketchActionsEnabled(const QVector<SketchAction>& actions, const bool enabled) {
    actionSystem_->setSketchActionsEnabled(actions, enabled);
    toolsWidget_->setSketchActionsEnabled(actions, enabled);
}

void UI::EditorPage::setSketchActionsVisible(const QVector<SketchAction>& actions, const bool visible) {
    toolsWidget_->setSketchActionsVisible(actions, visible);
}

void UI::EditorPage::setSketchActionsActive(const QVector<SketchAction>& actions, const bool active) { toolsWidget_->setSketchActionsActive(actions, active); }

void UI::EditorPage::setToolNavigationButtonEnabled(const ToolStackPage page, const bool enabled) { toolNavigation_->setPageButtonEnabled(page, enabled); }

void UI::EditorPage::setToolNavigationButtonVisible(const ToolStackPage page, const bool visible) { toolNavigation_->setPageButtonVisible(page, visible); }

void UI::EditorPage::setToolNavigationPage(const ToolStackPage page) { toolsWidget_->setStackPage(page); }

void UI::EditorPage::setSettings(const SettingsData& settings) {
    if (settingsPanel_) {
        settingsPanel_->setSettings(settings);
    }
    snapEnabled_ = settings.snapEnabled();
    updateShortcutContext();
}

void UI::EditorPage::updateShortcutContext() {
    if (!isVisible() || !toolsWidget_) {
        disableToolShortcuts();
        return;
    }
    const auto page = toolsWidget_->stackPage();
    actionSystem_->setSnapShortcutsEnabled(page == ToolStackPage::Snap && snapEnabled_);
    actionSystem_->setSketchConstraintShortcutsEnabled(page == ToolStackPage::Sketching);
}

void UI::EditorPage::disableToolShortcuts() {
    actionSystem_->setSnapShortcutsEnabled(false);
    actionSystem_->setSketchConstraintShortcutsEnabled(false);
}

void UI::EditorPage::setSnapToolActive(const SnapTool option, const bool active) {
    actionSystem_->setActive(actionIdFor(option), active);
    if (toolsWidget_) {
        toolsWidget_->setSnapToolActive(option, active);
    }
}
