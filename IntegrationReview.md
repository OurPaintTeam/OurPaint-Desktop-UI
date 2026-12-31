# Integration review for new_ui into dev

Scope covers the UI library, its host API, desktop and browser boundaries, styles, render surfaces, build pipeline and test programs. The working baseline for the issue review was [f8c7e25](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/commit/f8c7e25). The [integration PR](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/pull/1) tracks the combined result. Recheck its latest head before release.

## Remaining integration risks

| Priority and location | Trigger and impact | Evidence and next verification |
| --- | --- | --- |
| High · [first frame](Lib/Windows/FirstFrameWaiter.cc) and [renderer handoff](Lib/Render/RenderHostWidget.cc) | A new native surface may appear with stale or blank content on cold open or detach. The timeout can expire before actual geometry is visible. | [#47](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/issues/47) remains a Windows host check. Test small and slow files, record first swap and first geometry separately, then drag and menu detach, failure and cancellation. The UI paints an opaque base before native presentation and reports pending work. |
| High for large uploads · [FileSelection](Lib/Windows/FileSelection.cc) | Web selection receives full bytes. A dropped project uses `readAll()` and a temporary copy. Memory can grow with the file and repeated imports. | The callback checks lifetime and staging uses unique directories, guarded names and exclusive creation. Agree a size budget with the browser host and test cancellation, oversize input, cleanup and repeated uploads in a real browser. |
| Medium · [ActionSystem](Lib/Actions/ActionSystem.cc) | The inspected Desktop controller discards Diameter after UI dispatch. | [#35](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/issues/35) has a UI regression test for Diameter, Snap, disabled state and text input. The source trace below identifies the missing host mapping. |
| Medium · [file picker](Lib/Windows/FileSelection.cc) | Linux may show a fallback picker when the packaged Qt platform theme or portal is unavailable. | [#59](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/issues/59) needs a packaged shared/static comparison on X11 and Wayland. Check project open, folder selection and cancellation. The desktop library allows native dialogs. |
| Medium · host packaging | A missing Linux window, dock or launcher icon can have different causes. | [#56](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/issues/56) requires the packaged host, its desktop entry and icon resources. No application-icon override was added to the library. |
| Medium · [AppTheme](Lib/Appearance/AppTheme.cc), [translations](Lib/Localization/TranslationManager.h) and [logging](Lib/Diagnostics/ApplicationLogger.cc) | Explicit theme and logger installation change process-wide behavior. A shared translation manager couples language across windows. | The parent smoke test checks that constructing the manager leaves a sibling's style, palette and font untouched. Hosts needing independent themes or languages still need tree-scoped services. Review logs before sharing. |
| Medium · [public entry](include/OurPaint/UI/UIManager.h) | The public header forwards into the source tree. Private paths are still reachable from existing consumers. | The external consumer covers `add_subdirectory` with Qt Test disabled. A relocatable installed SDK remains separate work. |

## Desktop source trace

[Desktop dev at 6eb5e21](https://github.com/OurPaintTeam/OurPaint-Desktop/tree/6eb5e218f25881c3f6b90c647861bddfdbd23835/third_party) pins UI [f8c7e25](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/commit/f8c7e25106f02994412469c6f0e498dbae0745dc). The following findings come from source inspection. The UI tests ran separately against [7b6d287](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/commit/7b6d28781cb217211360fe276c2a7e8101c1e166). Reproduce on the actual Desktop build and record both revisions.

### Diameter dispatch

The [diameter_shortcut test](Tests/MainWindowTests.cc) observes one Diameter request from the menu action and one from the top-row 5 on Sketching. With Diameter disabled neither path emits a request. Snap still toggles Midpoint. An input receives the digit as text.

1. Desktop [routes the request](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/ourpaint_qt/controller/QtUIControllerActions.cc#L93-L103) to the active or explicitly addressed view. The [pinned UI catalog](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/blob/f8c7e25106f02994412469c6f0e498dbae0745dc/Lib/Controls/SketchToolTypes.cc#L86-L87) contains Diameter.
2. The [constraint lookup](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/ourpaint_qt/controller/QtUIControllerTools.cc#L20-L24) explicitly returns `std::nullopt` for Diameter. The [controller exits](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/ourpaint_qt/controller/QtUIControllerActions.cc#L326-L348) before highlighting, prompting or selecting a tool.
3. Desktop should implement diameter semantics and parameter handling, or disable this constraint through `setSketchActionsEnabled` while it remains unsupported. Keep the existing key mapping. Verify both invocation paths against a real circle in Desktop.

### Native integration

- **Detach.** [The host releases the source viewport](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/ourpaint_qt/controller/QtUIControllerViews.cc#L179-L189) before showing the destination and closes the source tab in the same call. There is no first-frame acknowledgement here. Keep a recoverable source until the destination presents the correct document. Trace cold open separately on Windows.
- **Linux icon.** [Application startup](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/ourpaint_qt/Application.cc#L57-L62) uses a bundled SVG, which the [consumer](Tests/Consumer/Main.cc) exercises. The [launcher entry](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/src/app/project/ProjectFileAssociation.cc#L325-L380) instead resolves `Icon=ourpaint` from the installed icon theme. Check both the packaged Resources directory and the installed hicolor entry, then identify the affected surface.
- **Linux picker.** The library permits native file and directory pickers. The [host build guide](https://github.com/OurPaintTeam/OurPaint-Desktop/blob/6eb5e218f25881c3f6b90c647861bddfdbd23835/README.md#L127-L131) describes a portal plugin for static builds. Inspect the final link and loaded platform theme, then check the D-Bus service and session backend before attributing a fallback to any one component.

## Correctness changes and tests

| Area | Evidence |
| --- | --- |
| Window ownership and close | Transferred windows have one owner, including rejection. Replacing a render retires its wait. Verify `main_render_window_lifetime`, `light_editor_render_window_lifetime`, `first_frame_waiter`, `ui_callback_lifetime` and `editor_window_lifecycle`. |
| Commands, edits and dialogs | Document availability survives switching and is discarded on close. Dispatch validates stale or disabled commands. Save As preserves the active ID and leaves persistence to the host. Verify `document_command_state`, `console_input_range`, `save_as` and `file_selection`. |
| Model, layout and gestures | Project names and paths are displayed as text. Renames update the confirmed row. Drag cancellation restores the source order. Verify `project_list`, `responsive_tool_strip`, `tab_in_place_reorder`, `drag_cancel` and `tab_detachment`. |
| Images and animation | The strip test observes one source paint for seven intermediate frames, no document resizes during motion and reuse on reversal. A completed collapse and expansion each change the document geometry once. Verify `tab_strip_snapshot`, `tab_strip_fractional_dpr`, `icon_pixmap_budget` and `tooltip_preview`. |

## Controlled measurements

Compare [b940348](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/commit/b940348b1961a60168f6882c9a6eb8972cbd6209) with [3e8c288](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/commit/3e8c288e559117951a8b5bd7144ea33a8497a569). Both used the same [benchmark](Tests/UiBenchmark.cc), copied with its CMake target into a temporary baseline checkout. Linux x86-64, GCC 14, Qt 6.8.2, Release `-O1 -DNDEBUG`, offscreen, DPR 1. Each cell gives baseline → updated median over five pairs of fresh processes. Each pair ran the baseline first.

| Items | Load and process events (ms) | Filter (ms) | Child widgets | Process peak RSS (MiB) | Toolbar workload (ms) |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 100 | 54.13 → 4.70 | 1.93 → 0.87 | 716 → 15 | 27.3 → 25.1 | 3.28 → 0.52 |
| 1,000 | 636.73 → 5.97 | 11.04 → 3.55 | 7,016 → 15 | 56.5 → 25.1 | 200.16 → 1.25 |
| 10,000 | 26,049.20 → 10.25 | 106.68 → 3.10 | 70,016 → 15 | 329.9 → 28.2 | 18,336.30 → 7.33 |

```sh
cmake -S . -B build-bench -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DBUILD_TESTING=ON
cmake --build build-bench --target ourpaint_ui_benchmark
for n in 100 1000 10000; do
    for run in 1 2 3 4 5; do
        QT_QPA_PLATFORM=offscreen ./build-bench/Tests/ourpaint_ui_benchmark "$n"
    done
done
```

The toolbar workload builds 50 layouts and makes 1,000 width queries per layout. Threshold construction is linear and lookup uses binary search. Checksums differ because the corrected layout removes a gap at hidden separators. The randomized reference test checks the new behavior. RSS includes Qt and the toolbar run. These figures measure a specific workload and cannot predict frame rate, first document paint or user input latency.

## Limits before expanding the optimization

Project filtering still scans the model. Tabs still own individual widgets. Profile large tab sets, RTL, IME, accessibility and mixed-DPR moves before replacing those widgets. The generated button schema currently covers two path controls. The experimental QRhi path covers one background. [Mesa readback](https://github.com/OurPaintTeam/OurPaint-Desktop-UI/actions/runs/52158029593/job/161284149992) verifies three sizes and colors. Compare real devices with QPainter, including idle CPU, memory, p95 and p99 frame times, before enabling it by default. A complete retained layout engine and window compositor remain future work.
