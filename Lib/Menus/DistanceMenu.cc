#include "DistanceMenu.h"

#include <QAction>

#include "../Controls/WidgetName.h"

namespace {
constexpr qsizetype DISTANCE_MENU_ACTION_COUNT = 5;
constexpr qsizetype FIRST_RADIUS_OR_DIAMETER_ACTION_INDEX = 3;
}  // namespace

UI::DistanceMenu::DistanceMenu(QWidget *parent) : BaseConstraintMenu(DISTANCE_CONSTRAINT_TYPES, parent) {
    setWidgetName(*this, WidgetName::DistanceMenu);
    const QList<QAction *> distanceActions = actions();
    if (distanceActions.size() == DISTANCE_MENU_ACTION_COUNT) {
        insertSeparator(distanceActions.at(FIRST_RADIUS_OR_DIAMETER_ACTION_INDEX));
    }
}
