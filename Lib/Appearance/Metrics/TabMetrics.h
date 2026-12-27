#ifndef OURPAINT_UI_METRICS_TABS_H
#define OURPAINT_UI_METRICS_TABS_H

#include "GeometryMetrics.h"
#include "WindowMetrics.h"

namespace UI::Metrics::Tabs {
// Document-tab geometry in Qt logical pixels and tab visual settings.
inline constexpr int DOCUMENT_TABS_HEIGHT = Window::TITLE_BAR_HEIGHT;
inline constexpr int DOCUMENT_TAB_INACTIVE_HEIGHT = DOCUMENT_TABS_HEIGHT - Geometry::FIVE_PIXELS;
inline constexpr int DOCUMENT_TAB_TOP_RADIUS = Geometry::TEN_PIXELS;
inline constexpr int DOCUMENT_TAB_ACTIVE_MARKER_WIDTH = Geometry::TEN_PIXELS;
inline constexpr int DOCUMENT_TAB_ACTIVE_MARKER_RADIUS = Geometry::SEVEN_PIXELS;

inline constexpr int DOCUMENT_TABS_RIGHT_INSET = Geometry::THREE_PIXELS;
inline constexpr int DOCUMENT_TAB_SPACING = Geometry::THREE_PIXELS;
inline constexpr int DOCUMENT_TAB_CONTENT_INSET = 1;
inline constexpr int DOCUMENT_TAB_TOTAL_CONTENT_INSET = DOCUMENT_TAB_CONTENT_INSET * 2;
inline constexpr int DOCUMENT_TAB_NAME_HORIZONTAL_PADDING = 12;
inline constexpr int DOCUMENT_TAB_TOTAL_NAME_PADDING = DOCUMENT_TAB_NAME_HORIZONTAL_PADDING * 2;
inline constexpr int DOCUMENT_TAB_HOVER_TEXT_LIGHTENING = 120;
inline constexpr int DOCUMENT_TAB_CLOSE_BUTTON_SIZE = 24;
inline constexpr int DOCUMENT_TAB_CLOSE_ICON_SIZE = 18;

#ifndef OURPAINT_WASM
inline constexpr int DOCUMENT_TAB_DETACH_VERTICAL_THRESHOLD = 48;
#endif

inline constexpr int DOCUMENT_TAB_MINIMUM_RENAME_WIDTH = 120;
inline constexpr int DOCUMENT_TAB_MAXIMUM_NAME_WIDTH = 220;
}  // namespace UI::Metrics::Tabs

#endif  // OURPAINT_UI_METRICS_TABS_H
