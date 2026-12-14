#include "ExportMenu.h"

#include "../Actions/ActionCatalog.h"
#include "../Controls/WidgetName.h"

UI::ExportMenu::ExportMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    setWidgetName(*this, WidgetName::ExportMenu);
    for (const auto& entry : actionDefinitions()) {
        if (entry.exportAction) {
            addAction(actionSystem.action(entry.id));
        }
    }
}
