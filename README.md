# OurPaint UI

`Lib` is the reusable desktop UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and does not depend on `App`. `App` is an optional demo application for testing the UI; it does not contain a modeling engine.

## UI overview

`UI::UIManager` is the single entry point for the host application. It coordinates pages, document tabs, editor windows, dialogs, settings, and UI state. The host provides document data and the OpenGL render widget, and handles requests emitted by the UI.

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

## Build

Requirements: CMake 3.22+, C++20, and Qt 6.4+ with Qt Widgets, OpenGL Widgets, SVG, and LinguistTools. Qt Network is planned for upcoming network features and is part of Qt Base.

If Qt is not installed, download the [developer materials release](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/releases/tag/qt-6.12.1-dev-assets) and follow the [Qt installation instructions](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/tree/build/qt-materials).

If you already have Qt installed, configure with the path to your Qt kit:

~~~sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.12.1/<kit>
cmake --build build --parallel
~~~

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

For detailed Qt installation and platform-specific build instructions, including dynamic and static builds, see the [Qt materials guide](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/tree/build/qt-materials).
