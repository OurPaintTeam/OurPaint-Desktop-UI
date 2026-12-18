#include "ToolActionButton.h"
#include "WidgetName.h"

#include "../Actions/ActionCatalog.h"
#include "../Appearance/Metrics.h"
#include "../Resources/ResourceInitializer.h"
#include "../Widgets/Panels/ConstraintToolTipPanel.h"

#include <QContextMenuEvent>
#include <QEnterEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QIcon>
#include <QEvent>
#include <QTimer>
#include <QEnterEvent>
#include <QSignalBlocker>

#include <utility>

UI::ToolActionButton::ToolActionButton(SketchAction action, QWidget *parent)
    : QToolButton(parent) {
    initializeResources();
    setIconSize(QSize(Metrics::TOOL_ACTION_ICON_SIZE, Metrics::TOOL_ACTION_ICON_SIZE));
    setFixedSize(Metrics::TOOL_ACTION_BUTTON_SIZE, Metrics::TOOL_ACTION_BUTTON_SIZE);
    setAutoRaise(true);
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::StrongFocus);
    setToolButtonStyle(Qt::ToolButtonIconOnly);
    setAction(std::move(action));
    connect(this, &QToolButton::clicked, this, [this]() {
        if (actionCanBeActivated()) {
            emit actionActivated(action_);
        }
    });
}

const UI::SketchAction& UI::ToolActionButton::action() const {
    return action_;
}

void UI::ToolActionButton::setAction(SketchAction action) {
    if (!isValidSketchAction(action) || (action == action_ && !objectName().isEmpty())) {
        return;
    }
    action_ = std::move(action);
    const auto iconPath = std::visit([](const auto type) {
        return iconResourcePath(type);
    }, action_);
    const QString name = actionObjectName(action_);

    assignObjectName(*this, name);
    setProperty("uiActionName", name);
    setIcon(QIcon(iconPath));
    updateToolTip();
    if (constraintToolTip_ && constraintToolTip_->isVisible()) {
        if (const auto *constraint = std::get_if<ConstraintType>(&action_)) {
            constraintToolTip_->showFor(*constraint, this);
        } else {
            constraintToolTip_->hide();
        }
    }
}

bool UI::ToolActionButton::setActiveAction(const SketchAction& action) {
    if (action_ != action || !isEnabled() || isHidden()) {
        return false;
    }
    setChecked(true);
    return true;
}

void UI::ToolActionButton::nextCheckState() {
}

bool UI::ToolActionButton::actionCanBeActivated() const {
    return true;
}

void UI::ToolActionButton::updateToolTip() {
    const auto text = std::visit([](const auto type) {
        return displayName(type);
    }, action_);
    if (std::holds_alternative<ConstraintType>(action_)) {
        setToolTip(QString());
    } else {
        setToolTip(text);
    }
    setAccessibleName(text);
}

QMenu *UI::ToolActionButton::selectionMenu() const {
    return selectionMenu_.data();
}

void UI::ToolActionButton::setSelectionMenu(QMenu *menu) {
    if (!menu) {
        return;
    }
    selectionMenu_ = menu;
    setProperty("uiMenuIndicator", true);
    menu->setParent(this, menu->windowFlags());
    connect(menu, &QMenu::aboutToShow, this, [this] {
        if (constraintToolTipShowTimer_) {
            constraintToolTipShowTimer_->stop();
        }
        if (constraintToolTip_) {
            constraintToolTip_->hide();
        }
    });
}

void UI::ToolActionButton::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::RightButton) {
        if (selectionMenu_) {
            selectionMenu_->popup(mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, height())));
        }
        event->accept();
        return;
    }
    QToolButton::mousePressEvent(event);
}

void UI::ToolActionButton::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::RightButton) {
        event->accept();
        return;
    }
    QToolButton::mouseReleaseEvent(event);
}

void UI::ToolActionButton::contextMenuEvent(QContextMenuEvent *event) {
    if (selectionMenu_ && !selectionMenu_->isVisible()) {
        selectionMenu_->popup(mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, height())));
    }
    event->accept();
}

void UI::ToolActionButton::enterEvent(QEnterEvent *event) {
    QToolButton::enterEvent(event);
    if (std::holds_alternative<ConstraintType>(action_)) {
        if (!constraintToolTipShowTimer_) {
            constraintToolTipShowTimer_ = new QTimer(this);
            constraintToolTipShowTimer_->setSingleShot(true);
            constraintToolTipShowTimer_->setInterval(Metrics::CONSTRAINT_TOOLTIP_SHOW_DELAY_MS);
            connect(constraintToolTipShowTimer_, &QTimer::timeout,
                    this, &ToolActionButton::showConstraintToolTip);
        }
        if (constraintToolTip_) {
            constraintToolTip_->cancelHide();
        }
        constraintToolTipShowTimer_->start();
    }
}

void UI::ToolActionButton::leaveEvent(QEvent *event) {
    if (constraintToolTipShowTimer_) {
        constraintToolTipShowTimer_->stop();
    }
    if (constraintToolTip_) {
        constraintToolTip_->scheduleHide();
    }
    QToolButton::leaveEvent(event);
}

void UI::ToolActionButton::showConstraintToolTip() {
    if (!underMouse()) {
        return;
    }
    const auto *constraint = std::get_if<ConstraintType>(&action_);
    if (!constraint) {
        return;
    }
    if (!constraintToolTip_) {
        constraintToolTip_ = new ConstraintToolTipPanel(this);
    }
    constraintToolTip_->showFor(*constraint, this);
}

void UI::ToolActionButton::changeEvent(QEvent *event) {
    QToolButton::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateToolTip();
    }
}

UI::ConstraintOptionToolButton::ConstraintOptionToolButton(
    const ConstraintOption option, QWidget *parent)
    : QToolButton(parent), option_(option) {
    initializeResources();
    setIconSize(QSize(Metrics::TOOL_ACTION_ICON_SIZE, Metrics::TOOL_ACTION_ICON_SIZE));
    setFixedSize(Metrics::TOOL_ACTION_BUTTON_SIZE, Metrics::TOOL_ACTION_BUTTON_SIZE);
    setAutoRaise(true);
    setProperty("uiSnapOptionButton", true);
    setAttribute(Qt::WA_Hover);
    setFocusPolicy(Qt::StrongFocus);
    setToolButtonStyle(Qt::ToolButtonIconOnly);
    setCheckable(true);
    setIcon(QIcon(iconResourcePath(option_)));
    assignObjectName(*this, objectNameFor(option_));
    setProperty("uiActionName", objectNameFor(option_));
    setToolTip(QString());
    updateOptionText();
    connect(this, &QToolButton::toggled, this, [this](const bool enabled) {
        repaint();
        emit optionToggled(option_, enabled);
    });
}

UI::ConstraintOption UI::ConstraintOptionToolButton::option() const {
    return option_;
}

void UI::ConstraintOptionToolButton::setOptionEnabled(const bool enabled) {
    const QSignalBlocker blocker(this);
    setChecked(enabled);
    repaint();
}

void UI::ConstraintOptionToolButton::updateOptionText() {
    setAccessibleName(displayName(option_));
}

void UI::ConstraintOptionToolButton::enterEvent(QEnterEvent *event) {
    QToolButton::enterEvent(event);
    if (!constraintToolTipShowTimer_) {
        constraintToolTipShowTimer_ = new QTimer(this);
        constraintToolTipShowTimer_->setSingleShot(true);
        constraintToolTipShowTimer_->setInterval(Metrics::CONSTRAINT_TOOLTIP_SHOW_DELAY_MS);
        connect(constraintToolTipShowTimer_, &QTimer::timeout,
                this, &ConstraintOptionToolButton::showConstraintToolTip);
    }
    if (constraintToolTip_) {
        constraintToolTip_->cancelHide();
    }
    constraintToolTipShowTimer_->start();
}

void UI::ConstraintOptionToolButton::leaveEvent(QEvent *event) {
    if (constraintToolTipShowTimer_) {
        constraintToolTipShowTimer_->stop();
    }
    if (constraintToolTip_) {
        constraintToolTip_->scheduleHide();
    }
    QToolButton::leaveEvent(event);
}

void UI::ConstraintOptionToolButton::showConstraintToolTip() {
    if (!underMouse()) {
        return;
    }
    if (!constraintToolTip_) {
        constraintToolTip_ = new ConstraintToolTipPanel(this);
    }
    constraintToolTip_->showFor(option_, this);
}

void UI::ConstraintOptionToolButton::changeEvent(QEvent *event) {
    QToolButton::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateOptionText();
    }
}
