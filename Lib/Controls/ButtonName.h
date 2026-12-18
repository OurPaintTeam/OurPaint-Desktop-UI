#ifndef OURPAINT_UI_BUTTONNAME_H
#define OURPAINT_UI_BUTTONNAME_H

#include <QString>

namespace UI {
    enum class ButtonName {
        MinimizeWindow,
        MaximizeWindow,
        RestoreWindow,
        CloseWindow,
        EditorLogo,
        EditorFile,
        EditorUndo,
        EditorRedo,
        EditorDocumentTabs,
        EditorConsole,
        EditorConstructionTree,
        EditorSettings,
        NewDocumentTab,
#ifndef OURPAINT_WASM
        LightEditorHome,
#endif
        CreateDocument,
        OpenDirectory,
        SettingsScriptsDirectory,
        SettingsProjectsDirectory,
#ifndef OURPAINT_WASM
        DeleteDocument,
        EditDocument,
#endif
        OverflowButtons
    };

    QString objectNameFor(ButtonName name);
    QString buttonIconResourcePath(ButtonName name);
}

#endif // OURPAINT_UI_BUTTONNAME_H
