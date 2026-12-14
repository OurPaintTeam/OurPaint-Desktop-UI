#include "OrientationMenu.h"

#include "../Controls/WidgetName.h"

UI::OrientationMenu::OrientationMenu(QWidget *parent)
    : BaseConstraintMenu(ORIENTATION_CONSTRAINT_TYPES, parent) {
    setWidgetName(*this, WidgetName::OrientationMenu);
}
