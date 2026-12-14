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
    if (!menu || !primitive || !menu->containsPrimitive(*primitive)) {
        return false;
    }
    menu->setCurrentPrimitive(*primitive);
    setAction(*primitive);
    setChecked(true);
    return true;
}
