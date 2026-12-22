#include "BaseMenu.h"

#include "../Appearance/Metrics/MenuMetrics.h"
#include "../Controls/WidgetName.h"

UI::BaseMenu::BaseMenu(QWidget *parent) : QMenu(parent) {
    setWidgetName(*this, WidgetName::BaseMenu);
    setSeparatorsCollapsible(false);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setContentsMargins(Metrics::Menus::MENU_HORIZONTAL_INSET, Metrics::Menus::MENU_VERTICAL_INSET, Metrics::Menus::MENU_HORIZONTAL_INSET,
                       Metrics::Menus::MENU_VERTICAL_INSET);
}
