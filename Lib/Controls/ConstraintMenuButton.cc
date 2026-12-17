#include "ConstraintMenuButton.h"

#include "../Menus/BaseConstraintMenu.h"

UI::ConstraintMenuButton::ConstraintMenuButton(const ConstraintType initialConstraint,
                                               BaseConstraintMenu *menu, QWidget *parent)
    : ToolActionButton(initialConstraint, parent) {
    setSelectionMenu(menu);
    if (!menu) {
        return;
    }
    menu->setCurrentConstraint(initialConstraint);
    connect(menu, &BaseConstraintMenu::constraintSelected, this,
            [this](const ConstraintType constraint) {
                setChecked(false);
                setAction(constraint);
                emit actionActivated(action());
            });
}

bool UI::ConstraintMenuButton::setActiveAction(const SketchAction& action) {
    const auto *constraint = std::get_if<ConstraintType>(&action);
    auto *menu = qobject_cast<BaseConstraintMenu *>(selectionMenu());
    if (!menu || !constraint || !menu->isConstraintVisible(*constraint) ||
        !menu->isConstraintEnabled(*constraint) || !isEnabled() || isHidden()) {
        return false;
    }
    menu->setCurrentConstraint(*constraint);
    setAction(*constraint);
    setChecked(true);
    return true;
}

bool UI::ConstraintMenuButton::setConstraintEnabled(const ConstraintType constraint,
                                                    const bool enabled) {
    auto *menu = qobject_cast<BaseConstraintMenu *>(selectionMenu());
    if (!menu || !menu->setConstraintEnabled(constraint, enabled)) {
        return false;
    }
    return true;
}

bool UI::ConstraintMenuButton::setConstraintVisible(const ConstraintType constraint, const bool visible) {
    auto *menu = qobject_cast<BaseConstraintMenu *>(selectionMenu());
    if (!menu || !menu->setConstraintVisible(constraint, visible)) {
        return false;
    }
    const auto *current = std::get_if<ConstraintType>(&action());
    if (!visible && current && *current == constraint) {
        const auto replacement = menu->firstEnabledVisibleConstraint();
        if (replacement) {
            menu->setCurrentConstraint(*replacement);
            setAction(*replacement);
        }
    }
    return true;
}

bool UI::ConstraintMenuButton::hasVisibleConstraints() const {
    const auto *menu = qobject_cast<const BaseConstraintMenu *>(selectionMenu());
    return menu && menu->hasVisibleConstraints();
}

bool UI::ConstraintMenuButton::actionCanBeActivated() const {
    const auto *constraint = std::get_if<ConstraintType>(&action());
    const auto *menu = qobject_cast<const BaseConstraintMenu *>(selectionMenu());
    return constraint && menu && menu->isConstraintVisible(*constraint) &&
           menu->isConstraintEnabled(*constraint);
}
