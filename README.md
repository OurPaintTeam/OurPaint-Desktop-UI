# OurPaint UI

Requires Qt 6.4+, CMake 3.22+, and C++20.

`Lib` is the reusable desktop UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and does not depend on `App`. `App` is an optional demo application for testing the UI; it does not contain a modeling engine.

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
| Tabs and editor windows | `createDocumentTab`, `renameDocumentTab`, `closeDocumentTab`, `createAndShowLightEditorWindow`, `closeLightEditorWindow` |
| Rendering and editor state | `setMainEditorRender`, `clearMainEditorRender`, `setMainEditorDofValue`, `setLightEditorDofValue`, `setUndoRedoEnabled` |
| Settings and tools | `setSettings`, `setLanguage`, `setConstraintButtonsVisible`, `setToolButtonsHighlighted`, `setDocumentActionEnabled` |
| Dialogs and notifications | `showSavePathDialog`, `showUnsavedChanges`, `showParameterInput`, `showNotification`, `hideNotification` |
| Close handling | `approveApplicationClose`, `approveLightEditorClose` |

Connect to Qt signals to handle UI requests and outcomes. The main signals include `actionRequested`, `savePathSelected`, `savePathCanceled`, `unsavedChangesChoice`, `parameterAccepted`, `applicationCloseRequested`, and `lightEditorCloseRequested`.

Use `setMainEditorRender(QOpenGLWidget*)` and `createAndShowLightEditorWindow()` to embed OpenGL widgets. Ownership passes to the UI container, which destroys the renderer when it is replaced or closed. `setMainEditorWindowRender(QWindow*)` and `createAndShowLightEditorWindowWithRenderWindow()` are also available when a native render window is needed.

## Build

Detailed build instructions are available [here](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/blob/build/qt-materials/README.md).
