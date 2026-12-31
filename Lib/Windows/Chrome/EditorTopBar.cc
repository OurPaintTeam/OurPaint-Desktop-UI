#include "EditorTopBar.h"

#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WindowMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Menus/AboutMenu.h"
#include "../../Menus/ExportMenu.h"
#include "../../Menus/FileMenu.h"
#include "../../Widgets/ResponsiveToolStrip.h"

UI::EditorTopBar::EditorTopBar(ActionSystem &actionSystem, QWidget *parent) : WindowTitleBar(parent), actionSystem_(&actionSystem) {
    setWidgetName(*this, WidgetName::EditorTopBar);
    clearTitle();
    setLeftLayoutExpanding(true);
    leftLayout()->setContentsMargins(Metrics::Window::EDITOR_TOP_BAR_LEFT_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                     Metrics::Geometry::ZERO_INSET);
    leftLayout()->setSpacing(Metrics::Geometry::ZERO_SPACING);
    leftLayout()->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    rightLayout()->setSpacing(Metrics::Window::EDITOR_TOP_BAR_RIGHT_BUTTON_SPACING);

    leftToolStrip_ = new ResponsiveToolStrip(Metrics::Window::TITLE_BAR_HEIGHT, Metrics::Window::TITLE_BAR_HEIGHT, this);
    leftLayout()->addWidget(leftToolStrip_, 1);

    const auto makeButton = [this, &actionSystem](const ActionId id, QWidget *parent) {
        const auto &definition = actionDefinition(id);
        Q_ASSERT(definition.buttonName);
        auto *button = new ToolButton(definition.buttonName.value(), parent);
        button->setFixedSize(Metrics::Window::TITLE_BAR_HEIGHT, Metrics::Window::TITLE_BAR_HEIGHT);
        button->setFocusPolicy(Qt::NoFocus);
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        actionSystem.bindButton(id, *button);
        toolbarButtons_.insert(id, button);
        return button;
    };

    logoButton_ = makeButton(ActionId::OpenAboutMenu, leftToolStrip_);
    fileButton_ = makeButton(ActionId::OpenFileMenu, leftToolStrip_);
    leftToolStrip_->addItem(logoButton_, false);
    leftToolStrip_->addItem(fileButton_);
    leftToolStrip_->addItem(makeButton(ActionId::Undo, leftToolStrip_));
    leftToolStrip_->addItem(makeButton(ActionId::Redo, leftToolStrip_));
    leftToolStrip_->addSeparator(Metrics::Window::EDITOR_TOP_BAR_SEPARATOR_HEIGHT);
    for (const auto id : {ActionId::ToggleDocumentTabs, ActionId::ToggleConsole, ActionId::ToggleConstructionTree}) {
        leftToolStrip_->addItem(makeButton(id, leftToolStrip_));
    }
#ifdef OURPAINT_WASM
    leftToolStrip_->addItem(makeButton(ActionId::ToggleSettings, leftToolStrip_));
#else
    rightLayout()->insertWidget(0, makeButton(ActionId::ToggleSettings, this));
#endif

    fileMenu_ = new FileMenu(actionSystem, this);
    connect(fileMenu_, &FileMenu::recentFilesHovered, this, &EditorTopBar::recentFilesHovered);
    exportMenu_ = new ExportMenu(actionSystem, fileMenu_);
    if (QAction *exportAction = actionSystem.action(ActionId::OpenExportMenu)) {
        exportAction->setMenu(exportMenu_);
    }
    aboutMenu_ = new AboutMenu(actionSystem, this);

    fileButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(fileButton_, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) { fileMenu_->popup(fileButton_->mapToGlobal(position)); });
    logoButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(logoButton_, &QWidget::customContextMenuRequested, this, [this](const QPoint &position) { aboutMenu_->popup(logoButton_->mapToGlobal(position)); });
}

void UI::EditorTopBar::showFileMenu() { fileMenu_->popup(fileButton_->mapToGlobal(QPoint(Metrics::Geometry::ZERO_COORDINATE, fileButton_->height()))); }

void UI::EditorTopBar::setRecentFiles(const QStringList &fullPaths) { fileMenu_->setRecentFiles(fullPaths); }

void UI::EditorTopBar::showAboutMenu() { aboutMenu_->popup(logoButton_->mapToGlobal(QPoint(Metrics::Geometry::ZERO_COORDINATE, logoButton_->height()))); }

void UI::EditorTopBar::setActionVisible(const ActionId actionId, const bool visible) {
    if (!visible) {
        if (QMenu *menu = menuForAction(actionId)) {
            menu->hide();
        }
    }
    const auto button = toolbarButtons_.value(actionId);
    if (!button) {
        return;
    }
    if (button->parentWidget() == leftToolStrip_) {
        leftToolStrip_->setItemAvailable(button, visible);
        return;
    }
    button->setVisible(visible);
}

void UI::EditorTopBar::setMenuEnabled(const ActionId menuAction, const bool enabled) {
    QMenu *menu = menuForAction(menuAction);
    if (!menu || !actionSystem_) {
        return;
    }
    actionSystem_->setEnabled(menuAction, enabled);
    menu->setEnabled(enabled);
    if (!enabled) {
        menu->hide();
    }
}

void UI::EditorTopBar::setMenuVisible(const ActionId menuAction, const bool visible) {
    QMenu *menu = menuForAction(menuAction);
    if (!menu || !actionSystem_) {
        return;
    }
    actionSystem_->setVisible(menuAction, visible);
    setActionVisible(menuAction, visible);
    if (!visible) {
        menu->hide();
    }
}

QMenu *UI::EditorTopBar::menuForAction(const ActionId menuAction) const {
    switch (menuAction) {
        case ActionId::OpenFileMenu:
            return fileMenu_;
        case ActionId::OpenExportMenu:
            return exportMenu_;
        case ActionId::OpenAboutMenu:
            return aboutMenu_;
        default:
            return nullptr;
    }
}
