#include "FileMenu.h"

#include "../Actions/ActionTypes.h"
#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"

#include <QAction>
#include <QIcon>

namespace {
    struct FileMenuIcon {
        UI::ActionId actionId;
        const char *resourcePath;
    };

    constexpr FileMenuIcon FILE_MENU_ICONS[]{
        {UI::ActionId::OpenDocumentFile, ":/OurPaint/Icons/FileMenu/FileOpen.svg"},
        {UI::ActionId::CreateDocument, ":/OurPaint/Icons/FileMenu/FileCreate.svg"},
        {UI::ActionId::OpenScriptFile, ":/OurPaint/Icons/FileMenu/Script.svg"},
        {UI::ActionId::OpenExportMenu, ":/OurPaint/Icons/FileMenu/Export.svg"},
        {UI::ActionId::SaveDocument, ":/OurPaint/Icons/FileMenu/Save.svg"},
        {UI::ActionId::SaveAllDocuments, ":/OurPaint/Icons/FileMenu/SaveAll.svg"}
    };
}

UI::FileMenu::FileMenu(ActionSystem& actionSystem, QWidget *parent) : BaseMenu(parent) {
    initializeResources();
    setWidgetName(*this, WidgetName::FileMenu);
    for (const auto& entry : FILE_MENU_ICONS) {
        if (QAction *action = actionSystem.action(entry.actionId)) {
            action->setIcon(QIcon(QString::fromLatin1(entry.resourcePath)));
        }
    }
    addAction(actionSystem.action(ActionId::OpenDocumentFile));
    addAction(actionSystem.action(ActionId::CreateDocument));
    addSeparator();
    addAction(actionSystem.action(ActionId::OpenExportMenu));
    addAction(actionSystem.action(ActionId::OpenScriptFile));
    addSeparator();
    addAction(actionSystem.action(ActionId::SaveDocument));
    addAction(actionSystem.action(ActionId::SaveAllDocuments));
}
