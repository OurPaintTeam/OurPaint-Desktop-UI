#include "CircleMenu.h"

#include "../Controls/WidgetName.h"

#include <QAction>

namespace {
    constexpr qsizetype CIRCLE_MENU_ACTION_COUNT = 6;
    constexpr qsizetype FIRST_CIRCLE_GROUP_ACTION_INDEX = 2;
    constexpr qsizetype TANGENT_CIRCLE_GROUP_ACTION_INDEX = 4;
}

UI::CircleMenu::CircleMenu(QWidget *parent)
    : BaseToolsMenu({PrimitiveType::CircleByRadius,
                     PrimitiveType::CircleByDiameter,
                     PrimitiveType::CircleThroughTwoPoints,
                     PrimitiveType::CircleThroughThreePoints,
                     PrimitiveType::CircleTangentToTwoLines,
                     PrimitiveType::CircleTangentToThreeLines}, parent) {
    setWidgetName(*this, WidgetName::CircleMenu);
    const QList<QAction *> circleActions = actions();
    if (circleActions.size() == CIRCLE_MENU_ACTION_COUNT) {
        insertSeparator(circleActions.at(FIRST_CIRCLE_GROUP_ACTION_INDEX));
        insertSeparator(circleActions.at(TANGENT_CIRCLE_GROUP_ACTION_INDEX));
    }
}
