#ifndef OURPAINT_UI_METRICS_TIMING_H
#define OURPAINT_UI_METRICS_TIMING_H

namespace UI::Metrics::Timing {
// Animation durations, delays, and timeouts in milliseconds.
inline constexpr int DOCUMENT_TABS_COLLAPSE_ANIMATION_MS = 190;
inline constexpr int DOCUMENT_TABS_EXPAND_ANIMATION_MS = 220;

inline constexpr int DOCUMENT_TAB_REORDER_ANIMATION_MS = 140;

#ifndef OURPAINT_WASM
inline constexpr int DOCUMENT_TAB_FLOAT_ANIMATION_MS = 70;
#endif

inline constexpr int NOTIFICATION_DISPLAY_DURATION_MS = 3000;

inline constexpr int CONSTRAINT_TOOLTIP_SHOW_DELAY_MS = 400;
inline constexpr int CONSTRAINT_TOOLTIP_HIDE_DELAY_MS = 250;

inline constexpr int MENU_EXPORT_SUBMENU_POPUP_DELAY_MS = 500;
inline constexpr int MENU_RECENT_SUBMENU_DELAY_MS = MENU_EXPORT_SUBMENU_POPUP_DELAY_MS;
}  // namespace UI::Metrics::Timing

#endif  // OURPAINT_UI_METRICS_TIMING_H
