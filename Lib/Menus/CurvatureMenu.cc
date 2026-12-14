#include "CurvatureMenu.h"

#include "../Controls/WidgetName.h"

UI::CurvatureMenu::CurvatureMenu(QWidget *parent)
    : BaseConstraintMenu(CURVATURE_CONSTRAINT_TYPES, parent) {
    setWidgetName(*this, WidgetName::CurvatureMenu);
}
