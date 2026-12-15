# OurPaint Desktop UI

`Lib` is the desktop UI library for OurPaint. It does not depend on `App` and is available as the CMake target `OurPaint::UI`. `App` is a demo for testing the UI: tabs, panels, dialogs, and the viewport grid. It does not include a modeling engine.

## Public API

`UI::UIManager` (defined in [`Application/UIManager.h`](Lib/Application/UIManager.h)) is the entry point. The host calls its methods to update the UI and connects to its Qt signals to receive user requests and UI events.

| Area | Methods |
| --- | --- |
| Pages and document list | `showStartPage`, `showEditorPage`, `setStartPageDocuments`, `renameStartPageDocument` |
| Document tabs and detached editors | `showDocument`, `createDocumentTab`, `renameDocumentTab`, `closeDocumentTab`, `createAndShowLightEditorWindow`, `closeLightEditorWindow` |
| Viewport and degrees of freedom | `setMainEditorRender`, `clearMainEditorRender`, `setMainEditorDofValue`, `setLightEditorDofValue` |
| Settings, language, and tools | `setSettings`, `setLanguage`, `setConstraintButtonsVisible`, `setToolButtonsHighlighted`, `setDocumentActionEnabled` |
| Dialogs and notifications | `showSavePathDialog`, `showUnsavedChanges`, `showParameterInput`, `showNotification`, `hideNotification` |
| Close approval | `approveLightEditorClose`, `approveApplicationClose` |

**Signals**

- `actionRequested(ActionRequest)` carries an `ActionId` and its payload, for example a request to open, save, or export a document, or select a sketch tool.
- `savePathSelected`, `savePathCanceled`, `unsavedChangesChoice`, and `parameterAccepted` report dialog outcomes.
- `startPageShown` and `activeDocumentChanged` report changes in the UI.
- `applicationCloseRequested` and `lightEditorCloseRequested` report close requests; `editorWindowClosed` and `lightEditorClosed` report window closures.

## Architecture and technology

- **Actions and naming.** `ActionCatalog` and `ActionSystem` share action definitions across buttons, menus, and keyboard shortcuts. `WidgetName` and `ButtonName` define stable Qt object names independently of translated labels.
- **Translations, styling, and resources.** `TranslationManager` handles translations. `AppTheme`, `AppStyle`, and `Metrics` define the palette, styling, and dimensions. Icons, fonts, translations, and GIF previews are bundled as Qt resources. Tooltips for geometric constraint buttons use `QMovie` and fall back to an icon when the animation is unavailable.
- **UI hierarchy.** Windows host pages built from tabs, toolbars, a workspace, and separate panels. Dialogs share a common base. The host supplies the viewport as a `QOpenGLWidget`.
- **Stack.** C++20, Qt 6.4+ (Widgets and OpenGL Widgets), and CMake 3.22+. Tests use Qt Test and run through CTest on Windows and Linux.

## Standalone releases

A tag ending in `-standalone` (for example, `v0.1.0-standalone`) selects the standalone workflow. Other tags use the standard archive workflow. Both workflows first run the full CI matrix and tests, then package the release; a failed check prevents publishing. Tags containing `-alpha.` or `-beta.` are published as GitHub prereleases. Pushes to `dev` and `main` run the CI matrix. The Linux archive also bundles Qt; unpack it and launch `./AppRun`.

- **Windows x64:** `OurPaint-windows-x64.exe`. The build links Qt and the C++ runtime statically, checks the executable's DLL imports, and tests launch without DLLs next to it. Windows system libraries and a working graphics driver are still required.
- **Linux x86_64:** `OurPaint-linux-x86_64.AppImage`, built on Ubuntu 24.04 with Qt and its plugins bundled. Make it executable before launching. If FUSE is unavailable, run `./OurPaint-linux-x86_64.AppImage --appimage-extract-and-run`. Compatibility with older distributions has not been verified.

The Linux AppImage script also supports a static Qt kit. Set `OURPAINT_STATIC_BUILD=ON` and point `QT_ROOT_DIR` at a static Qt installation to link Qt into the application before packaging it as an AppImage:

```bash
QT_ROOT_DIR=/path/to/static/qt OURPAINT_STATIC_BUILD=ON bash Scripts/BuildStandaloneLinux.sh
```

`OURPAINT_STATIC_BUILD=ON` is also available as a CMake option. It requires a static Qt kit on either Windows or Linux; the Windows helper builds its static Qt kit automatically. The normal CI build tests Windows with MSVC, MinGW GCC, and LLVM-MinGW, and tests Linux with GCC.

The diagnostic branch and manual workflow runs build artifacts without publishing a release. Before distributing a statically linked Qt build, review the [Qt license obligations](https://www.qt.io/development/open-source-lgpl-obligations), including notices and the applicable source and relinking requirements.

## Using only the library

To build without `App`, configure with `-DOURPAINT_BUILD_DEMO=OFF` and build the `ourpaint_ui` target. A CMake host can set the same option before `add_subdirectory()` and link to `OurPaint::UI`. The external consumer test exercises the public API, icons, and translations without the demo.
