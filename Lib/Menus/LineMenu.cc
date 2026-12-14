#include "LineMenu.h"

#include "../Controls/WidgetName.h"

UI::LineMenu::LineMenu(QWidget *parent)
    : BaseToolsMenu({PrimitiveType::Line, PrimitiveType::Polyline}, parent) {
    setWidgetName(*this, WidgetName::LineMenu);
}
