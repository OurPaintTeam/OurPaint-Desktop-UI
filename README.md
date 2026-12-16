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

The demo uses `Render::ViewportWidget`, a `QOpenGLWidget` that draws the grid with an OpenGL 3.3 core shader and vertex buffer. The controller passes it through the UI library for both the main and detached editors. Grid settings and theme colors apply to both. Middle-drag pans, right-drag orbits, and the wheel zooms. OpenGL initialization failures are logged.

Undo and redo are host-application responsibilities. The library's buttons and shortcuts emit `ActionId::Undo` or `ActionId::Redo` through `actionRequested`; `UIManager::setUndoRedoEnabled()` lets the host control whether those actions are available. The demo app does not implement document history.

## Build

See the [build instructions for Windows and Linux](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/blob/build/qt-materials/README.md).

## CI and releases

Pull requests targeting `dev` or `main`, and pushes to those branches, run the build and test matrix for MSVC, MinGW, LLVM-MinGW, and Linux GCC. Each matrix job runs the UI and application test suites; Linux also checks that another CMake project can consume the UI library. Longer memory checks run weekly or through the separate manual [Memory checks workflow](.github/workflows/memory.yml).

Static build verification can be started manually in GitHub Actions; it builds static Qt, runs the test suites, and uploads Windows EXE and Linux AppImage artifacts without publishing a release. When a `v*` version tag is pushed, the static workflow checks that stable tags point to `main` and alpha/beta tags point to `dev`, then creates or updates the GitHub Release with the Windows EXE and Linux AppImage. Dynamic Windows and Linux packages are assembled and uploaded manually by the maintainer. The standalone Windows EXE links the C++ runtime statically. The Linux AppImage uses static Qt but can still depend on system libraries such as glibc and graphics drivers.
