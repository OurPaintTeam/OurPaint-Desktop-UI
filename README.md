# OurPaint UI

Requires Qt 6.4+, CMake 3.22+, and C++20.

`Lib` is the reusable UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and supports desktop and WebAssembly builds.

## UI overview

`UI::UIManager` is the single entry point for the host application. It coordinates pages, document tabs, editor windows, dialogs, settings, and UI state. The host provides document data and a render widget or window, and handles requests emitted by the UI.

UI behavior is centralized:

- `ActionCatalog` and `ActionSystem` define actions used by menus, buttons, and shortcuts.
- `TranslationManager` manages UI languages.
- `WidgetName` and `ButtonName` provide consistent Qt object names.
- `AppTheme`, `AppStyle`, and `Metrics` define shared colors, styles, and dimensions.
- Icons, fonts, translations, and previews are bundled as Qt resources.

## UIManager API

See [`Lib/Application/UIManager.h`](Lib/Application/UIManager.h) for the public C++ interface.

| Area | Main methods |
| --- | --- |
| Pages and documents | `showStartPage`, `showEditorPage`, `setStartPageDocuments`, `showDocument` |
| Tabs and editor windows | `createDocumentTab`, `renameDocumentTab`, `closeDocumentTab`, `createAndShowLightEditorWindowWithRenderWindow`, `closeLightEditorWindow` |
| Rendering and editor state | `setMainEditorWindowRender`, `clearMainEditorRender`, `setMainEditorDofValue`, `setLightEditorDofValue`, `setUndoRedoEnabled` |
| Settings and tools | `setSettings`, `setLanguage`, `setConstraintButtonsVisible`, `setToolButtonsHighlighted`, `setDocumentActionEnabled` |
| Dialogs and notifications | `showSavePathDialog`, `showUnsavedChanges`, `showParameterInput`, `showNotification`, `hideNotification` |
| Close handling | `approveApplicationClose`, `approveLightEditorClose` |

Connect to Qt signals to handle UI requests and outcomes. The main signals include `actionRequested`, `savePathSelected`, `unsavedChangesChoice`, `parameterAccepted`, `applicationCloseRequested`, and `lightEditorCloseRequested`.

Desktop and WebAssembly hosts pass renderers through `setMainEditorWindowRender(QWindow*)`. Ownership passes to the UI container, which destroys the renderer when it is replaced or closed.

## Build

CMake builds the `OurPaint::UI` library by default. To build and run the test suite as well:

```sh
cmake -S . -B build -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH=/path/to/Qt/kit
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The `EMSCRIPTEN` toolchain variable enables the Web-specific `Lib` API and sources.
