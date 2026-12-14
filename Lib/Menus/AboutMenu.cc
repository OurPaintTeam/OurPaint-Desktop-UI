#include "AboutMenu.h"

#include "../Actions/ActionTypes.h"
#include "../Controls/WidgetName.h"

UI::AboutMenu::AboutMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    setWidgetName(*this, WidgetName::AboutMenu);
    addAction(actionSystem.action(ActionId::ShowAboutApplication));
}
