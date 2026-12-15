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

Use `setMainEditorWindowRender(QWindow*)` and `createAndShowLightEditorWindowWithRenderWindow()` to embed native render windows. Ownership passes to the UI container, which destroys the renderer when it is replaced or closed. The existing `QOpenGLWidget` entry points remain available.

The demo uses `AppUI::Render::ViewportWindow`: an OpenGL 3.3 core window with a dedicated rendering thread, shaders, and a vertex buffer for the grid. It renders on changes, coalesces pending frames, and stops its thread before destroying the native surface. Grid settings and theme colors apply to both main and detached editors. Middle-drag pans, right-drag orbits, and the wheel zooms. The previous `Render::ViewportWidget` implementation is retained in `App/Render` but is not instantiated by the controller. A driver supporting threaded desktop OpenGL 3.3 is required; initialization failures are logged.

Undo and redo are host-application responsibilities. The library's buttons and shortcuts emit `ActionId::Undo` or `ActionId::Redo` through `actionRequested`; `UIManager::setUndoRedoEnabled()` lets the host control whether those actions are available. The demo app does not implement document history.

## Build

Requirements: CMake 3.22+, C++20, and Qt 6.4+ with Qt Widgets, OpenGL Widgets, SVG, and LinguistTools.

The Qt SDK is needed to compile OurPaint from source, but not to run a packaged release. Dynamic Windows packages include Qt DLLs; dynamic Linux packages include Qt shared libraries and plugins. If you only want to run the application, download a package from [Releases](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/releases).

If you are building from source and do not have Qt installed, download the [developer materials](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/releases/tag/qt-6.12.1-dev-assets) and follow the [Qt installation guide](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/tree/build/qt-materials). Choose a Qt kit and C++ compiler from the same toolchain. The DLL ZIP is only a runtime package; it cannot replace the Qt SDK needed by CMake.

If you already have a compatible Qt kit, configure with its path. On Windows, also select the matching CMake generator and compiler; see the platform guide for exact commands.

~~~sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.1/<kit>
cmake --build build --parallel
~~~

For a standalone build, first build and install a static Qt kit with the same compiler, then configure with `-DOURPAINT_STATIC_BUILD=ON`. This option requires static Qt; it cannot convert a regular shared Qt kit into a static one. See the [Qt materials guide](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/tree/build/qt-materials) for the full static Qt and application commands.

The demo is enabled by default. To build only the UI library:

~~~sh
cmake -S . -B build-ui -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.1/<kit> -DOURPAINT_BUILD_DEMO=OFF
cmake --build build-ui --target ourpaint_ui --parallel
~~~

The library can also be added to another CMake project and linked through its public target:

~~~cmake
add_subdirectory(path/to/OurPaint-Desktop-UI)
target_link_libraries(MyApp PRIVATE OurPaint::UI)
~~~

To build and run the UI tests, configure with `-DBUILD_TESTING=ON` and run `ctest --test-dir build --output-on-failure`.

## CI and releases

Pull requests targeting `dev` or `main`, and pushes to those branches, run the build and test matrix for MSVC, MinGW, LLVM-MinGW, and Linux GCC. Each matrix job runs the UI and application test suites; Linux also checks that another CMake project can consume the UI library. Longer memory checks run weekly or through the separate manual [Memory checks workflow](.github/workflows/memory.yml).

Static build verification can be started manually in GitHub Actions; it builds static Qt, runs the test suites, and uploads Windows EXE and Linux AppImage artifacts without publishing a release. When a `v*` version tag is pushed, the static workflow checks that stable tags point to `main` and alpha/beta tags point to `dev`, then creates or updates the GitHub Release with the Windows EXE and Linux AppImage. Dynamic Windows and Linux packages are assembled and uploaded manually by the maintainer. The standalone Windows EXE links the C++ runtime statically. The Linux AppImage uses static Qt but can still depend on system libraries such as glibc and graphics drivers.

For detailed Qt installation and platform-specific build instructions, including dynamic and static builds, see the [Qt materials guide](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/tree/build/qt-materials).
