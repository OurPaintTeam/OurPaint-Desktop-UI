#include "ToolMenuButton.h"

#include "../Menus/BaseToolsMenu.h"

UI::ToolMenuButton::ToolMenuButton(const PrimitiveType initialTool, BaseToolsMenu *menu, QWidget *parent)
    : ToolActionButton(initialTool, parent) {
    setSelectionMenu(menu);
    if (!menu) {
        return;
    }
    menu->setCurrentPrimitive(initialTool);
    connect(menu, &BaseToolsMenu::primitiveSelected, this, [this](const PrimitiveType type) {
        setChecked(false);
        setAction(type);
        emit actionActivated(action());
    });
}

bool UI::ToolMenuButton::setActiveAction(const SketchAction& action) {
    const auto *primitive = std::get_if<PrimitiveType>(&action);
    auto *menu = qobject_cast<BaseToolsMenu *>(selectionMenu());
    if (!menu || !primitive || !menu->isPrimitiveVisible(*primitive) ||
        !menu->isPrimitiveEnabled(*primitive) || !isEnabled() || isHidden()) {
        return false;
    }
    menu->setCurrentPrimitive(*primitive);
    setAction(*primitive);
    setChecked(true);
    return true;
}

bool UI::ToolMenuButton::setPrimitiveEnabled(const PrimitiveType type, const bool enabled) {
    auto *menu = qobject_cast<BaseToolsMenu *>(selectionMenu());
    if (!menu || !menu->setPrimitiveEnabled(type, enabled)) {
        return false;
    }
    return true;
}

bool UI::ToolMenuButton::setPrimitiveVisible(const PrimitiveType type, const bool visible) {
    auto *menu = qobject_cast<BaseToolsMenu *>(selectionMenu());
    if (!menu || !menu->setPrimitiveVisible(type, visible)) {
        return false;
    }
    if (!visible && action() == SketchAction{type}) {
        if (const auto replacement = menu->firstVisiblePrimitive()) {
            menu->setCurrentPrimitive(*replacement);
            setAction(*replacement);
        } else {
            setChecked(false);
        }
    }
    return true;
}

bool UI::ToolMenuButton::hasVisiblePrimitives() const {
    const auto *menu = qobject_cast<const BaseToolsMenu *>(selectionMenu());
    return menu && menu->hasVisiblePrimitives();
}

bool UI::ToolMenuButton::actionCanBeActivated() const {
    const auto *primitive = std::get_if<PrimitiveType>(&action());
    const auto *menu = qobject_cast<const BaseToolsMenu *>(selectionMenu());
    return primitive && menu && menu->isPrimitiveVisible(*primitive) &&
           menu->isPrimitiveEnabled(*primitive);
}
