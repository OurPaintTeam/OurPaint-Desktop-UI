# OurPaint UI

Requires CMake 3.22+, C++20, and Qt 6.4+ with Widgets, OpenGL, Svg, and LinguistTools.

`Lib` is the reusable UI library for OurPaint. It exposes the CMake target `OurPaint::UI` and supports desktop and WebAssembly builds.

## UI overview

`UI::UIManager` is the single entry point for the host application. It coordinates pages, document tabs, editor windows, dialogs, settings, and UI state. The host provides document data and a render widget or window, and handles requests emitted by the UI.

UI behavior is centralized:

- `ActionCatalog` and `ActionSystem` define actions used by menus, buttons, and shortcuts.
- `TranslationManager` manages UI languages.
- `WidgetName` and `ButtonName` provide consistent Qt object names.
- `AppTheme`, `AppStyle`, and `Metrics` define shared colors, styles, and dimensions.
- Icons, fonts, translations, and previews are bundled as Qt resources.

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

Include `<Application/UIManager.h>` and create a `UI::UIManager` after creating your `QApplication`. Connect `UIManager::actionRequested` to your application's controller, then call `showStartPage()` or `showEditorPage()`. The application owns the document model, file I/O, and renderer creation; the library provides the UI.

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

## Build

Build the static UI library:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/kit
cmake --build build --config Release --target ourpaint_ui
```

### Static Qt

`ourpaint_ui` is always a static library. To link it into an executable that uses static Qt, use a **static Qt kit** and enable `OURPAINT_STATIC_BUILD`. This mode supports Linux and Windows (MSVC, MinGW, and LLVM-MinGW). Use the same compiler and architecture that were used to build the Qt kit. For MSVC, build Qt with `-static -static-runtime`.

```sh
cmake -S . -B build-static -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/static/Qt -DOURPAINT_STATIC_BUILD=ON -DBUILD_TESTING=ON
cmake --build build-static --target ourpaint_ui_tests
ctest --test-dir build-static -C Release --output-on-failure --no-tests=error
```

Run the commands in an x64 Developer Command Prompt for MSVC, or put your MinGW or LLVM-MinGW compiler on `PATH` and select it with `-DCMAKE_CXX_COMPILER` if needed. The test executable verifies that the static UI library links and starts; this repository does not build the host application. Static Qt does not remove dependencies on operating-system libraries.

### WebAssembly

Use a [Qt for WebAssembly kit and its matching Emscripten SDK](https://doc.qt.io/qt-6.5/wasm.html). Configure with the kit's `qt-cmake` (`qt-cmake.bat` on Windows):

```sh
/path/to/qt-wasm/bin/qt-cmake -S . -B build-wasm
cmake --build build-wasm --target ourpaint_ui
```

Emscripten sets the CMake variable `EMSCRIPTEN`. When it is set, the library selects its Web-specific sources and exports the C++ macro `OURPAINT_WASM` to targets linked against `OurPaint::UI`. Do not pass either as a manual substitute for the WebAssembly toolchain. This builds only a static library; the host application supplies its own executable entry point and browser page. Its public UI entry point is still `UI::UIManager`. For browser downloads, call `showDownloadDialog()` and start the download in the host only on `documentDownloadConfirmed`. Canceling or dismissing the dialog emits `documentDownloadCancelled` instead.
