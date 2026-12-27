# Architecture

## Host application and `UIManager`

[`UIManager`](Lib/Application/UIManager.h) is the single public entry point for integrating the UI. The host links `OurPaint::UI`, includes [`<OurPaint/UI/UIManager.h>`](include/OurPaint/UI/UIManager.h), creates a `QApplication`, then creates a `UI::UIManager` on the GUI thread. The manager owns the main window and coordinates pages, tabs, dialogs, commands, and render surfaces. The host owns the document model, persistence, geometry and solver logic, and renderer implementation. A UI request is not a completed document operation.

| Public API area | Representative methods |
| --- | --- |
| Navigation and start page | `showStartPage()`, `showEditorPage()`, `setStartPageDocuments()`, `setRecentFiles()` |
| Documents and tabs | `showDocument()`, `createDocumentTab()`, `activateDocumentTab()`, `updateDocumentTabInfo()`, `renameDocumentTab()`, `closeDocumentTab()` |
| Rendering and editor state | `setMainEditorWindowRender()`, `clearMainEditorRender()`, `setMainEditorDofValue()`, `setDocumentActionEnabled()`, `setUndoRedoEnabled()` |
| Tools, menus, and layout | `setActionEnabled()`, `setActionActive()`, `setActionVisible()`, `setMenuVisible()`, `setEditorPanelVisible()`, `setToolNavigationPage()` |
| Settings and language | `setSettings()`, `setLanguage()` |
| Dialogs and shutdown | `showSavePathDialog()` (desktop), `showDownloadDialog()`, `showUnsavedChanges()`, `showParameterInput()`, `approveApplicationClose()` |
| Lightweight editor (desktop only) | `createAndShowLightEditorWindowWithRenderWindow()`, `setLightEditorDofValue()`, `closeLightEditorWindow()`, `approveLightEditorClose()` |

Undo/Redo have translated tooltip hints and remain available as button/menu commands. Their actual Qt keyboard bindings are not registered by default, so host keyboard input can pass through. Call `setUndoRedoShortcutsEnabled(true)` to opt in across the main and Light Editor windows, or pass `false` to unregister the bindings again. This setting is independent of per-document command availability (`setUndoRedoEnabled()`).

Connect the manager's signals before presenting the first page:

| Signal | What the host does with it |
| --- | --- |
| `actionRequested(ActionRequest)` | Dispatch by `request.id` and inspect the typed `request.payload`. This is the command channel for actions such as opening, saving, renaming, closing, undo/redo, tools, and settings. |
| `activeDocumentChanged(documentId)`, `startPageShown()`, `recentFilesHovered()` | Synchronize the active document and refresh start-page or recent-file data as needed. A document ID of zero means no active tab. |
| `consoleCommandRequested(documentId, command)` | Handle one nonblank line on Enter. The ID is captured at submission, even when the user switched tabs while typing. The command excludes the prompt and preserves whitespace. Without an active document or a connected receiver the console retains the line and displays a hint. |
| `documentDownloadConfirmed(documentId)`, `documentDownloadCancelled(documentId)` | Start the download only on confirmation. Cancel or dismiss the download dialog to receive the cancellation signal instead; it is not an unsaved-changes decision. |
| `savePathSelected(documentId, fullPath)`, `unsavedChangesChoice(documentId, choice)` | Handle the selected path or apply the user's save/discard/cancel decision. The dialogs do not persist project data. |
| `parameterAccepted(documentId, constraint, value)` | Apply the accepted parameter to the host's document or solver. |
| `applicationCloseRequested()`, `editorWindowClosed()` | Resolve unsaved work before calling `approveApplicationClose()`. The second signal reports the window has closed. |
| `lightEditorCloseRequested(documentId)`, `lightEditorClosed(documentId)` | The desktop-only equivalents for a lightweight editor. Approve with `approveLightEditorClose(documentId)` when the host is ready. |
| `notificationPresentationReady()` | Report that the window can present a notification after a page or render transition. |

For example, after creating `QApplication` and the application's controller:

```cpp
UI::UIManager ui;
QObject::connect(&ui, &UI::UIManager::actionRequested, &ui,
                 [&controller](const UI::ActionRequest& request) {
                     controller.handleUiAction(request);
                 });
ui.showStartPage();
```

Here, `controller.handleUiAction()` belongs to the host. For a rename, for example, the host updates its document and calls `renameDocumentTab()` once the change succeeds. This keeps menus and widgets independent of the document engine and lets a different host reuse the same interface.

[`ActionCatalog`](Lib/Actions/ActionCatalog.h) describes the available actions. [`ActionSystem`](Lib/Actions/ActionSystem.h) binds `QAction` instances, shortcuts, and buttons and sends [`ActionRequest`](Lib/Actions/ActionTypes.h) values. Each window has its own action scope; the host can handle requests through the same manager.

Use `setDocumentActionEnabled(id, action, enabled)` for a known document. Switching tabs restores its values, and closing the tab clears them. `setActionEnabled(action, enabled)` replaces the default and clears existing overrides for that action in the affected windows. Dispatch checks availability again before forwarding an action, including after a file picker returns.

On desktop, **Save As** takes the active document when the dialog opens. The manager consumes `SaveDocumentAs` and emits `savePathSelected` on acceptance. Cancellation leaves the tab open without an unsaved-changes decision. The host writes the file and sends the new metadata back after a successful save. WebAssembly uses the download flow.

The visible editor chooses which tool shortcuts are active. `ToolStackPage::Sketching` enables sketch constraints, while `ToolStackPage::Snap` enables snap tools when snapping is turned on. For example, `1` selects Distance in Sketching and toggles Coincident in Snap. Neither group runs on Appearance, with the editor hidden or while typing in a text field. The original `ToolStackPage::Constraints` name remains an alias for `Snap`.

## Windows, pages, tabs, and rendering

- [`MainWindow`](Lib/Windows/MainWindow.h) hosts [`StartPage`](Lib/Pages/StartPage.h) and [`EditorPage`](Lib/Pages/EditorPage.h). It coordinates page transitions, editor reveal and approved close. Notifications are available on the start page and after editor reveal. Approving close cancels any pending frame wait and blocks notifications.
- [`FirstFrameWaiter`](Lib/Windows/FirstFrameWaiter.h) waits for the first frame of an uninitialized `QOpenGLWindow` or a three-second timeout. Whichever arrives first completes the wait once. Replacing, clearing or destroying the renderer invalidates the old wait. [`BaseWindow`](Lib/Windows/BaseWindow.h) runs the page and window animations.
- [`TabPanelWidget`](Lib/Widgets/Editor/TabPanelWidget.h) manages the tab strip; [`DocumentTabWidget`](Lib/Widgets/Editor/DocumentTabWidget.h) represents one document tab. [`DocumentInfo`](Lib/Documents/DocumentInfo.h) carries the document ID, path, and name. The editor routes tab actions through `ActionSystem` and announces the active document through `UIManager`; the host remains responsible for creating, opening, renaming, and closing documents.
- [`LightEditorWindow`](Lib/Windows/LightEditorWindow.h) hosts [`LightEditorPage`](Lib/Pages/LightEditorPage.h) and a renderer for one document. The host opens it with `createAndShowLightEditorWindowWithRenderWindow(document, renderer)` using a valid nonzero document ID. The lightweight editor and its manager API are not compiled for WebAssembly.
- [`RenderHostWidget`](Lib/Render/RenderHostWidget.h) supplies the render area's background and layout. The host can plug in **any renderer exposed as a `QWindow` supported by the target platform**, such as its own `QOpenGLWindow` subclass. Pass it to `setMainEditorWindowRender(renderer)` on desktop or WebAssembly, or to the lightweight editor method on desktop. The container owns the window once attached: replacing or clearing the render, or destroying its editor window, deletes it. Do not delete it from the host or attach the same instance to two containers. The UI does not supply or require a particular rendering engine.

The desktop lightweight editor takes ownership at the call boundary. An ID of zero rejects the request and destroys the incoming window. The host must pass a fresh window for each attachment. For a pending OpenGL view the editor displays a status outside the native surface. The wait timeout releases UI feedback even if no document geometry has been presented.

### Project rows and tab transitions

[`ProjectListModel`](Lib/Widgets/Start/ProjectListModel.cc) indexes nonempty, unique paths and keeps case-folded search keys. [`ProjectListView`](Lib/Widgets/Start/ProjectListView.cc) draws visible rows with a delegate and uses a real line editor for renaming. Host updates determine the committed name and membership. A rename that leaves the row visible updates just that row.

[`TabDragSession`](Lib/Widgets/Editor/TabDragSession.h) keeps the source order until the drag resolves. Escape restores it. Normal reordering moves existing layout items. [`TabStripSlide`](Lib/Widgets/Editor/TabStripSlide.cc) reserves space when expansion starts and releases it after collapse finishes. It captures only the strip, skips focused or moving tabs and restores live widgets on invalidation. The document container never goes through `QWidget::render()`.

### Detaching a document on desktop

The context menu and a drop outside the tab strip both send `ActionId::DetachDocument` with the source `DocumentID`. The source tab stays in place. The host prepares the new renderer and editor, then calls `UIManager::closeDocumentTab(id)` once the destination is ready. If the operation fails or is cancelled, leave the tab open. The host should keep the underlying document alive when it removes the source tab.

For code using the tab widget directly, `requestDocumentDetach()` and `documentDetachRequested` replace `detachDocumentTab()` and `documentTabDetached`. The public `UIManager::actionRequested` payload is unchanged.

### Platform-specific window chrome

[`BaseWindow`](Lib/Windows/BaseWindow.h), [`FramelessWindow`](Lib/Windows/Chrome/FramelessWindow.h), and [`FramelessBehavior`](Lib/Windows/Chrome/FramelessBehavior.h) separate the shared window and title-bar widgets from native window handling. On Windows, [`FramelessBehaviorWin.cc`](Lib/Windows/Chrome/FramelessBehaviorWin.cc) handles Win32/DWM integration and native hit testing. On Linux, Qt's system move and resize are used where available, with platform-specific handling for Wayland and X11. On WebAssembly the main window is anchored to the canvas; utility panels can use manual movement within the UI. The controls share the same visual design, but window-manager behavior depends on the platform.

## Shared UI services

| Class or module | Responsibility |
| --- | --- |
| [Grouped UI metrics](Lib/Appearance/Metrics) | Component-specific geometry, visual values, and timings. Include the relevant header and use its `UI::Metrics` group. |
| [`AppTheme`](Lib/Appearance/AppTheme.h), [`AppStyle`](Lib/Appearance/AppStyle.h) | Shared palettes, typography roles, and custom Qt control painting. The application defines the visual style instead of inheriting each system's default widget theme. |
| [`TranslationManager`](Lib/Localization/TranslationManager.h) | Binds `TextId` values to labels, buttons, actions, tooltips, and other text; updates existing widgets when the UI language changes. |
| [`ResourceInitializer`](Lib/Resources/ResourceInitializer.cc) | `initializeResources()` registers Qt resources once: icons, fonts, compiled translations, and the GIF previews used for constraints and snapping. See [icons](Lib/Resources/Resources_icons.qrc) and [previews](Lib/Resources/Resources_videos.qrc). |
| [`WidgetName`](Lib/Controls/WidgetName.h), [`ButtonName`](Lib/Controls/ButtonName.h) | Central typed widget and button identifiers. `setWidgetName()` assigns stable Qt object names for lookup, tests, and diagnostics; button identifiers also map to icon resources. |
| [`ApplicationLogger`](Lib/Diagnostics/ApplicationLogger.h), `LogContextScope` | On `install()`, the logger captures Qt messages and standard C++ streams. Records carry a level, category, and, when available, the widget's object name. Each desktop run creates an exclusive UTC/PID/UUID-named log in the application's local data `Logs` directory, or `OurPaint-Logs` under the temporary directory. A session owns its 5 MiB log and one backup until shutdown. Retention keeps the 10 newest completed sessions per directory and skips live or unverified sessions. The startup record includes PID and the host's `QCoreApplication::applicationVersion()` (or `unknown`). WebAssembly still writes to standard error. `LogContextScope` adds context to messages within a scope. |
| [`SettingsData`](Lib/Settings/SettingsData.h), [`SettingsPanel`](Lib/Widgets/Panels/SettingsPanel.h) | `SettingsData` carries typed values such as language, theme, solver, grid, and snapping. `SettingsPanel` emits `settingChanged`; the editor forwards it as `ActionId::UpdateSettings` with a `SettingsChangePayload`. The host can validate and persist the change and send the resulting settings back through `UIManager::setSettings()`. |

### Generated styles and caches

[GenerateStyle.cmake](Lib/Appearance/Styles/GenerateStyle.cmake) runs on the build host. It checks palette roles and button properties, resolves inheritance and writes `OurPaintStyle.generated.h`. Update [Buttons.style](Lib/Appearance/Styles/Buttons.style) for the path and settings path buttons. Update the Main, Dark and Light palettes together when changing a role. Other controls still use the grouped metrics and `AppStyle` helpers.

[`IconPixmapCache`](Lib/Appearance/IconPixmapCache.cc) belongs to one style on the GUI thread. Lookup includes icon identity, palette, logical size, device ratio, mode, state and resolved tint. A miss rasterizes at the requested ratio and tints light monochrome artwork. Changing the theme clears the entries. The cache budgets up to 2 MiB of pixel data and leaves the global cache limit alone. A separate transient tab snapshot accepts up to 4 MiB of RGBA pixels per strip, including fractional DPR rounding. Actual memory includes platform overhead.

`UIManager` leaves the application's style intact. Calling `AppTheme::applyTo(QApplication&, ...)` explicitly changes the application style, palette, font and tooltip defaults for the whole process. See [rendering](docs/Rendering.md) and [logging](docs/Logger.md) for the boundaries of those services.

### UI metrics

Use the focused headers in [Lib/Appearance/Metrics](Lib/Appearance/Metrics). For example, include `Appearance/Metrics/TabMetrics.h` and use `UI::Metrics::Tabs::DOCUMENT_TAB_SPACING`.

- `Geometry` and `Typography` are shared logical-pixel building blocks and font sizes.
- `Window`, `Tabs`, `Tools`, `Workspace`, and `StartPage` own their component geometry.
- `Menus`, `Dialogs`, `Notifications`, and `Settings` own their layouts and visual values.
- `Timing` holds animation durations, delays, and timeouts in milliseconds.

Geometry in these groups is in Qt logical pixels. Counts, ratios, and visual multipliers are not pixel sizes. No metric in this set represents raw device pixels. Existing device-pixel conversions (for example, pixmap alignment and native window coordinates) stay at the rendering or platform boundary. Do not apply DPR a second time to QWidget layout values.

`Appearance/Metrics.h` only forwards the grouped headers. Code using the old flat names must qualify constants with their group.
