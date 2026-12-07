#include "ToolbarNavigationWidget.h"

#include <QButtonGroup>
#include <QEvent>
#include <QHBoxLayout>
#include <QPushButton>
#include <QSizePolicy>
#include <QStyle>

namespace {
    constexpr int kStripHeight = 28;
    constexpr int kButtonHeight = 20;
    constexpr int kHorizontalPad = 10;
    constexpr int kButtonSpacing = 6;
}


UI::ToolbarNavigationWidget::ToolbarNavigationWidget(QWidget *parent)
    : QWidget(parent) {
    setObjectName(QStringLiteral("ToolbarNavigation"));
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(kStripHeight);

    setupLayout();
    setupButtons();
    translate();
}


UI::WorkspaceMode UI::ToolbarNavigationWidget::currentMode() const {
    if (appearanceButton_ && appearanceButton_->isChecked()) {
        return WorkspaceMode::Appearance;
    }
    return WorkspaceMode::Sketching;
}


void UI::ToolbarNavigationWidget::setCurrentMode(const WorkspaceMode mode) {
    QPushButton *target =
            (mode == WorkspaceMode::Appearance) ? appearanceButton_ : sketchingButton_;
    if (target && !target->isChecked()) {
        target->setChecked(true);
        applyButtonStyles();
        emit modeChanged(mode);
    }
}


void UI::ToolbarNavigationWidget::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::ToolbarNavigationWidget::setupLayout() {
    layout_ = new QHBoxLayout(this);
    layout_->setContentsMargins(kHorizontalPad, 0, kHorizontalPad, 0);
    layout_->setSpacing(kButtonSpacing);
}


void UI::ToolbarNavigationWidget::setupButtons() {
    group_ = new QButtonGroup(this);
    group_->setExclusive(true);

    auto makeButton = [this]() {
        auto *btn = new QPushButton(this);
        btn->setCheckable(true);
        btn->setFlat(true);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setFixedHeight(kButtonHeight);
        btn->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
        layout_->addWidget(btn);
        return btn;
    };

    sketchingButton_ = makeButton();
    appearanceButton_ = makeButton();

    group_->addButton(sketchingButton_, static_cast<int>(WorkspaceMode::Sketching));
    group_->addButton(appearanceButton_, static_cast<int>(WorkspaceMode::Appearance));
    sketchingButton_->setChecked(true);

    connect(group_, &QButtonGroup::idClicked, this, [this](int id) {
        applyButtonStyles();
        emit modeChanged(static_cast<WorkspaceMode>(id));
    });

    layout_->addStretch();
    applyButtonStyles();
}


void UI::ToolbarNavigationWidget::translate() const {
    if (sketchingButton_) {
        sketchingButton_->setText(tr("Sketching"));
        sketchingButton_->setToolTip(tr("Switch to sketching mode"));
    }
    if (appearanceButton_) {
        appearanceButton_->setText(tr("Appearance"));
        appearanceButton_->setToolTip(tr("Switch to appearance settings"));
    }
}


void UI::ToolbarNavigationWidget::applyButtonStyles() const {
    auto stylize = [](QPushButton *btn, const bool active) {
        if (!btn) { return; }
        btn->setObjectName(active
                               ? QStringLiteral("ActiveButtonNavigationTools")
                               : QStringLiteral("NotActiveButtonNavigationTools"));
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
        btn->update();
    };

    const WorkspaceMode mode = currentMode();
    stylize(sketchingButton_, mode == WorkspaceMode::Sketching);
    stylize(appearanceButton_, mode == WorkspaceMode::Appearance);
}
