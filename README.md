# OurPaint UI

Requires CMake 3.22+, C++20, and Qt 6.4+ with Widgets, OpenGL, Svg, and LinguistTools.

`Lib` is the reusable UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and supports desktop and WebAssembly builds.

## UI overview

`UI::UIManager` is the single entry point for the host application. It coordinates pages, document tabs, editor windows, dialogs, settings, and UI state. The host provides document data and a render window, and handles requests emitted by the UI.

UI behavior is centralized:

- `ActionCatalog` and `ActionSystem` define actions used by menus, buttons, and shortcuts.
- `TranslationManager` manages UI languages.
- `WidgetName` and `ButtonName` provide consistent Qt object names.
- `AppTheme`, `AppStyle`, and `Metrics` define shared colors, styles, and dimensions.
- Icons, fonts, translations, and previews are bundled as Qt resources.

## Documentation

| Guide | Start here to |
| --- | --- |
| [Integration](docs/Integration.md) | Create a session and connect host operations |
| [Architecture](Architecture.md) | Check ownership, commands and signals |
| [Styles](docs/Styles.md) | Change a palette or a button variant |
| [Rendering](docs/Rendering.md) | Attach a view, animate a widget or try the QRhi background |
| [Logging](docs/Logger.md) | Inspect a session and understand retention |
| [Building and testing](docs/Build.md) | Choose a Qt kit and verify a consumer |
| [Changelog](CHANGELOG.md) | Check migration requirements |

## Integrate the library

Add the checkout as a CMake subdirectory and link the public target to your existing Qt application:

```cmake
add_subdirectory(third_party/UI)
target_link_libraries(my_app PRIVATE OurPaint::UI)
```

When added as a subdirectory, OurPaint leaves the parent's `BUILD_TESTING` setting intact and skips its own tests by default. To include the UI tests, enable CTest in the parent and configure with `-DBUILD_TESTING=ON -DOURPAINT_UI_BUILD_TESTS=ON`. This requires Qt Test. A standalone desktop build enables the UI tests by default when `BUILD_TESTING` is on.

The [minimal consumer](Tests/Consumer) disables Qt Test discovery and runs its own smoke test. Run these commands from the repository root with Qt on the CMake search path.

```sh
cmake -S Tests/Consumer -B build-consumer -DBUILD_TESTING=ON
cmake --build build-consumer --config Release
ctest --test-dir build-consumer -C Release --output-on-failure --no-tests=error
```

Include [`<OurPaint/UI/UIManager.h>`](include/OurPaint/UI/UIManager.h) and create a `UI::UIManager` after creating your `QApplication`. Connect `UIManager::actionRequested` to your application's controller, then call `showStartPage()` or `showEditorPage()`. The application owns the document model, file I/O, and renderer creation. The library provides the UI.

## UIManager API

See [`Lib/Application/UIManager.h`](Lib/Application/UIManager.h) for the public C++ interface.

| Area | Main methods |
| --- | --- |
| Pages and documents | `showStartPage`, `showEditorPage`, `setStartPageDocuments`, `showDocument`, `setConstructionTreeModel` |
| Tabs and editor windows | `createDocumentTab`, `renameDocumentTab`, `closeDocumentTab`, `createAndShowLightEditorWindowWithRenderWindow`, `closeLightEditorWindow` |
| Rendering and editor state | `setMainEditorWindowRender`, `clearMainEditorRender`, `setMainEditorDofValue`, `setLightEditorDofValue`, `setUndoRedoEnabled` |
| Settings and tools | `setSettings`, `setLanguage`, `setConstraintButtonsVisible`, `setToolButtonsHighlighted`, `setDocumentActionEnabled` |
| Dialogs and notifications | `showSavePathDialog`, `showUnsavedChanges`, `showParameterInput`, `showNotification`, `hideNotification` |
| Close handling | `approveApplicationClose`, `approveLightEditorClose` |

Connect to Qt signals to handle UI requests and outcomes. The main signals include `actionRequested`, `savePathSelected`, `unsavedChangesChoice`, `parameterAccepted`, `applicationCloseRequested`, and `lightEditorCloseRequested`.

Desktop and WebAssembly hosts pass renderers through `setMainEditorWindowRender(QWindow*)`. Ownership passes to the UI container, which destroys the renderer when it is replaced or closed.

### Construction tree

Call `ui.setConstructionTreeModel(document.id, model)` on the GUI thread with a nonzero document ID and a host-owned `QAbstractItemModel*`. The tree follows the active tab. Closing the tab forgets the binding. Passing `nullptr` or destroying the model clears the tree for that document.

The view uses the model's item flags and sends edits to its `setData()` implementation. Use a read-only model for unsupported edits. The optional `UI::ConstructionTreeModel` starts with empty Name and Value columns and supports numeric editors through its `NumericValueRole`.

## Styles and rendering

The build generates C++ palettes and path button variants from [the style sources](Lib/Appearance/Styles). The default path uses Qt Widgets and QPainter. A tab-strip animation may temporarily reuse a bounded QPixmap. Native document windows stay outside the capture area.

An [experimental desktop surface](docs/Rendering.md) renders only the tool navigation background with QRhiWidget. It requires both a build option and a runtime opt-in. The default library build has no ShaderTools or private Qt header requirement.

## Build

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --target ourpaint_ui_tests
ctest --test-dir build --output-on-failure --no-tests=error
```

See the [build guide](docs/Build.md) for static Qt, WebAssembly and offline documentation.
