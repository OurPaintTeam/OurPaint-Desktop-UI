# Integrating the UI

Link `OurPaint::UI` in an existing Qt Widgets application. The target supplies include paths, resources and compile definitions. The namespace in C++ is `UI`. The prefix in the CMake alias and include path identifies the library. See [the build guide](Build.md) for kit selection.

## Start a session

```cpp
#include <OurPaint/UI/UIManager.h>
#include <QApplication>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    UI::UIManager ui;
    QObject::connect(&ui, &UI::UIManager::applicationCloseRequested, &ui, [&ui] {
        // This minimal host has no unsaved data.
        ui.approveApplicationClose();
    });
    ui.showStartPage();
    return app.exec();
}
```

Construct the manager on the GUI thread after the application. Destroy it before the application. In a real editor, connect the signals in the [architecture guide](../Architecture.md) before calling `showStartPage()`. Keep file operations, solver work and persistence in the host.

## Open and update a document

1. Receive `actionRequested`. Read the command ID and check the matching alternative in `ActionRequest::payload` with `std::get_if`.
2. Validate input and load the document. Assign a unique nonzero ID. Send its `DocumentInfo` and a fresh [render window](Rendering.md) to the UI.
3. Bind a host-owned tree model with `setConstructionTreeModel`. Mutate the model on the GUI thread. Clearing the binding or destroying the model clears the view.
4. Send command availability for this document. Undo and Redo shortcuts are opt-in. The host can keep handling them while using the UI buttons.
5. On Save As, persist only after `savePathSelected`. Return the updated path and name after writing succeeds. A cancelled dialog leaves the document intact.

## Project list

The first occurrence of each nonempty path supplies its name. Repeating the same effective list preserves the rename editor and delete confirmation. Replacing the list closes a pending confirmation. The host still decides whether to rename or delete a file.

With focus on a row, press Enter to open, F2 to rename, Delete to request deletion or Shift+F10 to open the action menu. The browser build also offers Ctrl+D for download.

## Editor tabs

Use Tab and Shift+Tab to reach tab labels, Close and New tab. While a label has focus, Left and Right follow the current strip order. Press Space to activate the focused control. New tab opens the name editor. Enter submits the name and Escape cancels. Closing still requires the host to accept the request. The strip registers no window-wide keyboard shortcuts.

## Close or detach

Resolve pending work before calling `approveApplicationClose()` or `approveLightEditorClose(id)`. For a detach request, keep the source tab until the destination can display the document. Close only the source tab on success. A cancellation or renderer failure must leave the source document usable.

## Browser host

Supply the executable and page with a matching Emscripten SDK. Start a download only after `documentDownloadConfirmed`. Treat the temporary import path as session data and copy any data that must outlive the UI. The lightweight editor is desktop-only.
