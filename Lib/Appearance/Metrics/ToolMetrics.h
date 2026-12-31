#ifndef OURPAINT_UI_METRICS_TOOLS_H
#define OURPAINT_UI_METRICS_TOOLS_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Tools {
// Tool navigation, tool strips, and their overflow layout in Qt logical pixels.
inline constexpr int TOOL_NAVIGATION_HEIGHT = 26;
inline constexpr int TOOL_NAVIGATION_TOP_INSET = Geometry::ZERO_SIZE;
inline constexpr int TOOL_NAVIGATION_HORIZONTAL_INSET = 10;
inline constexpr int TOOL_NAVIGATION_BUTTON_HEIGHT = Geometry::TWENTY_PIXELS;
inline constexpr int TOOL_NAVIGATION_BUTTON_ICON_GAP = Geometry::FOUR_PIXELS;
inline constexpr int TOOL_NAVIGATION_BUTTON_HORIZONTAL_INSET = Geometry::SIX_PIXELS;
inline constexpr int TOOL_NAVIGATION_CORNER_RADIUS = Geometry::TEN_PIXELS;
inline constexpr int TOOLS_BAR_HEIGHT = Geometry::FORTY_PIXELS + Geometry::ONE_PIXEL;
inline constexpr int TOOL_ACTION_BUTTON_SIZE = 38;
inline constexpr int TOOL_ACTION_ICON_SIZE = 30;
inline constexpr int TOOL_SCROLLBAR_HEIGHT = 2;
inline constexpr int TOOL_DIVIDER_INSET = 1;
inline constexpr int TOOL_ACTION_SEPARATOR_HEIGHT = TOOL_ACTION_BUTTON_SIZE - TOOL_DIVIDER_INSET * 2;

inline constexpr int TOOLS_OVERFLOW_PANEL_INSET = Geometry::SIX_PIXELS;
inline constexpr int TOOLS_OVERFLOW_PANEL_TOTAL_INSET = TOOLS_OVERFLOW_PANEL_INSET * 2;
inline constexpr int TOOLS_OVERFLOW_CONTENT_SPACING = Geometry::TWO_PIXELS;
inline constexpr int TOOLS_OVERFLOW_ICON_MAX_SIZE = Geometry::TWENTY_FOUR_PIXELS;
inline constexpr int TOOLS_OVERFLOW_ICON_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int RESPONSIVE_PANEL_FRAME_INSET = Geometry::TWELVE_PIXELS;
inline constexpr int TOOLBAR_BUTTON_GAP = Geometry::TWO_PIXELS;
}  // namespace UI::Metrics::Tools

#endif  // OURPAINT_UI_METRICS_TOOLS_H
