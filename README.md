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

Include `<Application/UIManager.h>` and create a `UI::UIManager` after creating your `QApplication`. Connect `UIManager::actionRequested` to your application's controller, then call `showStartPage()` or `showEditorPage()`. The application owns the document model, file I/O, and renderer creation; the library provides the UI.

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

Build the static UI library:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/kit
cmake --build build --config Release --target ourpaint_ui
```

### WebAssembly

Use a [Qt for WebAssembly kit and its matching Emscripten SDK](https://doc.qt.io/qt-6.5/wasm.html). Configure with the kit's `qt-cmake` (`qt-cmake.bat` on Windows):

```sh
/path/to/qt-wasm/bin/qt-cmake -S . -B build-wasm
cmake --build build-wasm --target ourpaint_ui
```

Emscripten sets the CMake variable `EMSCRIPTEN`. When it is set, the library selects its Web-specific sources and exports the C++ macro `OURPAINT_WASM` to targets linked against `OurPaint::UI`. Do not pass either as a manual substitute for the WebAssembly toolchain. This builds only a static library; the host application supplies its own executable entry point and browser page. Its public UI entry point is still `UI::UIManager`. For browser downloads, `showDownloadDialog()` and `documentDownloadConfirmed` handle confirmation; the host performs the download.

## High-DPI notifications

Notifications appear above the embedded render window. On Wayland, a non-grabbing popup is anchored to the bottom-right corner of the owner. On X11, a tooltip window keeps the requested position. Other platforms use tool windows. All positions and sizes are in Qt device-independent pixels. When the main window moves between displays, the popup follows its parent on Wayland. On desktops with global window coordinates, the UI keeps it within the owner's available screen area. See the [Qt High DPI documentation](https://doc.qt.io/qt-6/highdpi.html).
