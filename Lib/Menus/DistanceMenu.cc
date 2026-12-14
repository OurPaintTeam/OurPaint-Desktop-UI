#include "DistanceMenu.h"

#include "../Controls/WidgetName.h"

UI::DistanceMenu::DistanceMenu(QWidget *parent)
    : BaseConstraintMenu(DISTANCE_CONSTRAINT_TYPES, parent) {
    setWidgetName(*this, WidgetName::DistanceMenu);
}
