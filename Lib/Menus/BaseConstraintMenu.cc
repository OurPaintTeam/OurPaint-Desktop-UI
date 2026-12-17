#include "BaseConstraintMenu.h"

#include "../Appearance/Metrics.h"

#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"
#include "../Widgets/Panels/ConstraintToolTipPanel.h"

#include <QAction>
#include <QEvent>
#include <QIcon>
#include <QMenu>
#include <QRect>
#include <QTimer>

UI::BaseConstraintMenu::BaseConstraintMenu(const std::span<const ConstraintType> constraints, QWidget *parent)
    : BaseMenu(parent) {
    initializeResources();
    setWidgetName(*this, WidgetName::BaseConstraintMenu);

    constraintToolTipShowTimer_ = new QTimer(this);
    constraintToolTipShowTimer_->setSingleShot(true);
    constraintToolTipShowTimer_->setInterval(Metrics::CONSTRAINT_TOOLTIP_SHOW_DELAY_MS);
    connect(constraintToolTipShowTimer_, &QTimer::timeout,
            this, &BaseConstraintMenu::showHoveredConstraintToolTip);
    connect(this, &QMenu::hovered, this, [this](QAction *action) {
        constraintToolTipShowTimer_->stop();
        if (constraintToolTip_) {
            constraintToolTip_->scheduleHide();
        }
        const auto constraint = actions_.constFind(action);
        if (constraint == actions_.cend()) {
            hoveredAction_ = nullptr;
            return;
        }
        hoveredAction_ = action;
        hoveredConstraint_ = constraint.value();
        constraintToolTipShowTimer_->start();
    });
    connect(this, &QMenu::aboutToHide, this, [this]() {
        constraintToolTipShowTimer_->stop();
        if (constraintToolTip_) {
            constraintToolTip_->hide();
        }
        hoveredAction_ = nullptr;
    });

    for (const ConstraintType constraint : constraints) {
        auto *action = addAction(QIcon(iconResourcePath(constraint)), displayName(constraint));
        assignObjectName(*action, objectNameFor(constraint));
        action->setToolTip(QString());
        action->setCheckable(true);
        actions_.insert(action, constraint);
        actionOrder_.append(action);
        connect(action, &QAction::triggered, this, [this, constraint]() {
            setCurrentConstraint(constraint);
            hide();
            emit constraintSelected(constraint);
        });
    }
}

void UI::BaseConstraintMenu::setCurrentConstraint(const ConstraintType constraint) {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        action.key()->setChecked(action.value() == constraint && action.key()->isVisible() &&
                                 action.key()->isEnabled());
    }
}

bool UI::BaseConstraintMenu::containsConstraint(const ConstraintType constraint) const {
    return actions_.values().contains(constraint);
}

bool UI::BaseConstraintMenu::isConstraintVisible(const ConstraintType constraint) const {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        if (action.value() == constraint) {
            return action.key()->isVisible();
        }
    }
    return false;
}

bool UI::BaseConstraintMenu::hasVisibleConstraints() const {
    for (QAction *action : actionOrder_) {
        if (action->isVisible()) {
            return true;
        }
    }
    return false;
}

std::optional<UI::ConstraintType> UI::BaseConstraintMenu::firstVisibleConstraint() const {
    for (QAction *action : actionOrder_) {
        if (action->isVisible()) {
            return actions_.value(action);
        }
    }
    return std::nullopt;
}

std::optional<UI::ConstraintType> UI::BaseConstraintMenu::firstEnabledVisibleConstraint() const {
    for (QAction *action : actionOrder_) {
        if (action->isVisible() && action->isEnabled()) {
            return actions_.value(action);
        }
    }
    return std::nullopt;
}

bool UI::BaseConstraintMenu::isConstraintEnabled(const ConstraintType constraint) const {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        if (action.value() == constraint) {
            return action.key()->isEnabled();
        }
    }
    return false;
}

bool UI::BaseConstraintMenu::setConstraintEnabled(const ConstraintType constraint,
                                                  const bool enabled) {
    for (auto action = actions_.begin(); action != actions_.end(); ++action) {
        if (action.value() == constraint) {
            action.key()->setEnabled(enabled);
            return true;
        }
    }
    return false;
}

bool UI::BaseConstraintMenu::setConstraintVisible(const ConstraintType constraint, const bool visible) {
    for (auto action = actions_.begin(); action != actions_.end(); ++action) {
        if (action.value() == constraint) {
            action.key()->setVisible(visible);
            return true;
        }
    }
    return false;
}

void UI::BaseConstraintMenu::changeEvent(QEvent *event) {
    BaseMenu::changeEvent(event);
    if (event->type() != QEvent::LanguageChange) {
        return;
    }
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        const QString text = displayName(action.value());
        action.key()->setText(text);
        action.key()->setToolTip(QString());
    }
}

void UI::BaseConstraintMenu::showHoveredConstraintToolTip() {
    if (!isVisible() || !hoveredAction_ || activeAction() != hoveredAction_) {
        return;
    }

    const QRect actionRect = actionGeometry(hoveredAction_);
    if (!actionRect.isValid()) {
        return;
    }
    const QRect globalMenuRect(mapToGlobal(QPoint(Metrics::ZERO_COORDINATE, Metrics::ZERO_COORDINATE)), size());
    const QRect globalActionRect(mapToGlobal(actionRect.topLeft()), actionRect.size());
    if (!constraintToolTip_) {
        constraintToolTip_ = new ConstraintToolTipPanel(this);
    }
    constraintToolTip_->showForMenuAction(hoveredConstraint_, globalMenuRect, globalActionRect);
}
