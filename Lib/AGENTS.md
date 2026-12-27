# Architecture rules for library changes

Read [the repository guide](../AGENTS.md) and [host contract](../Architecture.md) first. Use this map to place a change and identify its regression test.

| Responsibility | Change here | Verify |
| --- | --- | --- |
| Host boundary | [UIManager](Application/UIManager.cc) and [public include](../include/OurPaint/UI/UIManager.h) | `public_header_consumer` and the independent [consumer](../Tests/Consumer) |
| Requests, action IDs, availability | [Actions](Actions) owns definitions and dispatch per window | `document_command_state`, `diameter_shortcut` and `tool_shortcut_context` |
| Native integration, file picking and the first frame | [Windows](Windows), [window chrome](Windows/Chrome) and [Render](Render) | `first_frame_waiter`, `file_selection`, both render lifetime tests |
| Editing, tabs and panels | [Pages](Pages) orchestrates [widgets](Widgets) | `tab_detachment`, `drag_cancel`, `panel_visibility`, `console_input_range` |
| Project lists and construction model | [Start](Widgets/Start) and [Models](Models) | `project_list` and `construction_tree_documents` |
| Appearance and translation | [Styles](Appearance/Styles), [Metrics](Appearance/Metrics), [Localization](Localization) | `style_generator`, `icon_pixmap_budget`, `translation_catalog` |
| Session records and preferences | [Diagnostics](Diagnostics) and [Settings](Settings) | `application_logger_sessions` and `settings_step_controls` |

## Dependency and lifetime checks

The host calls UIManager. The manager coordinates windows. Windows own pages and local action scopes. Pages compose widgets. Send typed requests back up the chain. Keep persistence, geometry solving, model ownership and document rendering in the host. A widget must not reach through the application singleton to find the active document.

Use one owning mechanism for a Qt object at a time. When transferring a QWindow, cover the rejection path before releasing ownership. QPointer only observes lifetime. Before calling a host slot, capture the ID by value. For queued work provide a QObject context, and recheck a surviving object and the current operation after a nested event loop.

Keep platform-specific chrome in its implementation. Test both sides of desktop-only guards. Do not expose private QRhi headers through the public header. The default configuration must still compile with Qt 6.4 and WebAssembly.

## Cost and invalidation

For every cache identify its owner, key, memory limit, invalidation triggers and fallback. Keep QPixmap on the GUI thread. Layout uses logical units. Apply DPR once at the image boundary. Avoid capturing native render windows, forcing application-wide cache limits or using a synchronous repaint for each animation step.

Review changes against [the integration findings](../IntegrationReview.md) and update evidence when closing a remaining host question.
