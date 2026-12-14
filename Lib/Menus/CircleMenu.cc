#include "CircleMenu.h"

#include "../Controls/WidgetName.h"

UI::CircleMenu::CircleMenu(QWidget *parent)
    : BaseToolsMenu({PrimitiveType::CircleByRadius,
                     PrimitiveType::CircleByDiameter,
                     PrimitiveType::CircleThroughTwoPoints,
                     PrimitiveType::CircleThroughThreePoints,
                     PrimitiveType::CircleTangentToTwoLines,
                     PrimitiveType::CircleTangentToThreeLines}, parent) {
    setWidgetName(*this, WidgetName::CircleMenu);
}
