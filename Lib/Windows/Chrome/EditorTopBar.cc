#include "EditorTopBar.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Menus/AboutMenu.h"
#include "../../Menus/ExportMenu.h"
#include "../../Menus/FileMenu.h"
#include "../../Widgets/ResponsiveToolStrip.h"

#include <QAction>
#include <QHBoxLayout>
#include <QMenu>
#include <QToolButton>

UI::EditorTopBar::EditorTopBar(ActionSystem& actionSystem, QWidget *parent)
    : WindowTitleBar(parent) {
    setWidgetName(*this, WidgetName::EditorTopBar);
    clearTitle();
    setLeftLayoutExpanding(true);
    leftLayout()->setContentsMargins(Metrics::EDITOR_TOP_BAR_LEFT_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    leftLayout()->setSpacing(Metrics::ZERO_SPACING);
    leftLayout()->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    rightLayout()->setSpacing(Metrics::EDITOR_TOP_BAR_RIGHT_BUTTON_SPACING);

    auto *leftToolStrip = new ResponsiveToolStrip(Metrics::TITLE_BAR_HEIGHT,
                                                   Metrics::TITLE_BAR_HEIGHT, this);
    leftLayout()->addWidget(leftToolStrip, 1);

    const auto makeButton = [&actionSystem](const ActionId id, QWidget *parent) {
        const auto& definition = actionDefinition(id);
        Q_ASSERT(definition.buttonName);
        auto *button = new ToolButton(definition.buttonName.value(), parent);
        button->setFixedSize(Metrics::TITLE_BAR_HEIGHT, Metrics::TITLE_BAR_HEIGHT);
        button->setFocusPolicy(Qt::NoFocus);
        button->setToolButtonStyle(Qt::ToolButtonIconOnly);
        actionSystem.bindButton(id, *button);
        return button;
    };

    logoButton_ = makeButton(ActionId::OpenAboutMenu, leftToolStrip);
    fileButton_ = makeButton(ActionId::OpenFileMenu, leftToolStrip);
    leftToolStrip->addItem(logoButton_, false);
    leftToolStrip->addItem(fileButton_);
    leftToolStrip->addItem(makeButton(ActionId::Undo, leftToolStrip));
    leftToolStrip->addItem(makeButton(ActionId::Redo, leftToolStrip));
    leftToolStrip->addSeparator(Metrics::EDITOR_TOP_BAR_SEPARATOR_HEIGHT);
    for (const auto id : {ActionId::ToggleDocumentTabs, ActionId::ToggleConsole,
                          ActionId::ToggleConstructionTree}) {
        leftToolStrip->addItem(makeButton(id, leftToolStrip));
    }
    rightLayout()->insertWidget(0, makeButton(ActionId::ToggleSettings, this));

    fileMenu_ = new FileMenu(actionSystem, this);
    exportMenu_ = new ExportMenu(actionSystem, fileMenu_);
    if (QAction *exportAction = actionSystem.action(ActionId::OpenExportMenu)) {
        exportAction->setMenu(exportMenu_);
    }
    aboutMenu_ = new AboutMenu(actionSystem, this);

    fileButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(fileButton_, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) {
        fileMenu_->popup(fileButton_->mapToGlobal(position));
    });
    logoButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(logoButton_, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) {
        aboutMenu_->popup(logoButton_->mapToGlobal(position));
    });
}

void UI::EditorTopBar::showFileMenu() {
    fileMenu_->popup(fileButton_->mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, fileButton_->height())));
}

void UI::EditorTopBar::showAboutMenu() {
    aboutMenu_->popup(logoButton_->mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, logoButton_->height())));
}

