#include "BaseMenu.h"

#include "../Appearance/Metrics.h"

#include "../Controls/WidgetName.h"

UI::BaseMenu::BaseMenu(QWidget *parent) : QMenu(parent) {
    setWidgetName(*this, WidgetName::BaseMenu);
    setSeparatorsCollapsible(false);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setContentsMargins(Metrics::MENU_HORIZONTAL_INSET, Metrics::MENU_VERTICAL_INSET,
                       Metrics::MENU_HORIZONTAL_INSET, Metrics::MENU_VERTICAL_INSET);
}
