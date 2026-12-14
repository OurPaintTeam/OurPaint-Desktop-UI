#include "FileMenu.h"

#include "../Actions/ActionTypes.h"
#include "../Controls/WidgetName.h"

UI::FileMenu::FileMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    setWidgetName(*this, WidgetName::FileMenu);
    addAction(actionSystem.action(ActionId::OpenDocumentFile));
    addAction(actionSystem.action(ActionId::CreateDocument));
    addSeparator();
    addAction(actionSystem.action(ActionId::OpenExportMenu));
    addAction(actionSystem.action(ActionId::OpenScriptFile));
    addSeparator();
    addAction(actionSystem.action(ActionId::SaveDocument));
    addAction(actionSystem.action(ActionId::SaveAllDocuments));
}
