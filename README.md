# OurPaint UI

Requires Qt 6.4+, CMake 3.22+, and C++20.

`Lib` is the reusable UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and supports desktop and WebAssembly builds. `AppDesktop` is the optional desktop demo application; `AppWeb` is the optional WebAssembly host. Neither demo contains a modeling engine.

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
| Editor and documents | `showEditorPage` (desktop), `showEditor` (WebAssembly), `showDocument` |
| Start page (desktop only) | `showStartPage`, `setStartPageDocuments`, `renameStartPageDocument` |
| Tabs and editor windows | `createDocumentTab`, `renameDocumentTab`, `closeDocumentTab`, `createAndShowLightEditorWindowWithRenderWindow`, `closeLightEditorWindow` |
| Rendering and editor state | `setMainEditorWindowRender`, `clearMainEditorRender`, `setMainEditorDofValue`, `setLightEditorDofValue`, `setUndoRedoEnabled` |
| Settings and tools | `setSettings`, `setLanguage`, `setConstraintButtonsVisible`, `setToolButtonsHighlighted`, `setDocumentActionEnabled` |
| Dialogs and notifications | `showSavePathDialog`, `showUnsavedChanges`, `showParameterInput`, `showNotification`, `hideNotification` |
| Close handling | `approveApplicationClose`, `approveLightEditorClose` |

On desktop, opening a project delivers an `OpenDocumentFile` action with its path. On WebAssembly,
the same Open command opens the browser picker and `UIManager::documentFileOpenRequested(name, contents)`
delivers the filename and raw `QByteArray` without a local path. WebAssembly opens the editor directly
and has no start page or recent-files list. The host application is responsible for decoding the contents.

Connect to Qt signals to handle UI requests and outcomes. The main signals include `actionRequested`, `savePathSelected`, `unsavedChangesChoice`, `parameterAccepted`, `applicationCloseRequested`, and `lightEditorCloseRequested`. The save-path and unsaved-changes dialogs and their signals are desktop-only, as are document deletion, renaming recent files from the start page, and the separate Light Editor window (including detach and return actions).

WebAssembly uses `DownloadDocument` and `DownloadAllDocuments` instead of the desktop save actions. Both are emitted through `actionRequested` only after confirmation; the host handles the actual file download.

Desktop and WebAssembly hosts pass renderers through `setMainEditorWindowRender(QWindow*)`. Ownership passes to the UI container, which destroys the renderer when it is replaced or closed. Both applications use `QOpenGLWindow` renderers through this path.

## Build

Detailed build instructions are available [here](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/blob/build/qt-materials/README.md).

With a desktop Qt kit, the default demo target comes from `AppDesktop`. With a Qt for WebAssembly kit, CMake selects `AppWeb`; the `EMSCRIPTEN` toolchain variable enables the Web-specific `Lib` API and sources.
