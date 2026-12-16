#include "DistanceMenu.h"

#include "../Controls/WidgetName.h"

#include <QAction>

namespace {
    constexpr qsizetype DISTANCE_MENU_ACTION_COUNT = 5;
    constexpr qsizetype FIRST_RADIUS_OR_DIAMETER_ACTION_INDEX = 3;
}

UI::DistanceMenu::DistanceMenu(QWidget *parent)
    : BaseConstraintMenu(DISTANCE_CONSTRAINT_TYPES, parent) {
    setWidgetName(*this, WidgetName::DistanceMenu);
    const QList<QAction *> distanceActions = actions();
    if (distanceActions.size() == DISTANCE_MENU_ACTION_COUNT) {
        insertSeparator(distanceActions.at(FIRST_RADIUS_OR_DIAMETER_ACTION_INDEX));
    }
}
