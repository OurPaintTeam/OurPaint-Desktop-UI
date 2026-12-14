#include "ArcMenu.h"

#include "../Controls/WidgetName.h"

UI::ArcMenu::ArcMenu(QWidget *parent)
    : BaseToolsMenu({PrimitiveType::ArcByRadius,
                     PrimitiveType::ArcThroughThreePoints,
                     PrimitiveType::ArcByDiameter}, parent) {
    setWidgetName(*this, WidgetName::ArcMenu);
}
