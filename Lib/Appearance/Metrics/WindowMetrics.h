#ifndef OURPAINT_UI_METRICS_WINDOW_H
#define OURPAINT_UI_METRICS_WINDOW_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Window {
// Main window and frameless panel chrome in Qt logical pixels.
inline constexpr int APPLICATION_WINDOW_DEFAULT_WIDTH = Geometry::NINE_HUNDRED_SIXTY_PIXELS;
inline constexpr int APPLICATION_WINDOW_DEFAULT_HEIGHT = Geometry::FIVE_HUNDRED_FORTY_PIXELS;
inline constexpr int APPLICATION_WINDOW_MINIMUM_WIDTH = Geometry::SIX_HUNDRED_FORTY_PIXELS;
inline constexpr int APPLICATION_WINDOW_MINIMUM_HEIGHT = Geometry::FOUR_HUNDRED_TWENTY_PIXELS;
inline constexpr int WINDOW_RESIZE_BORDER = Geometry::EIGHT_PIXELS;
inline constexpr int WINDOW_CORNER_MARGIN = Geometry::EIGHTEEN_PIXELS;

inline constexpr int TITLE_BAR_HEIGHT = 35;

inline constexpr int WINDOW_BUTTON_WIDTH = 46;

inline constexpr int TITLE_BAR_LEFT_INSET = Geometry::FOURTEEN_PIXELS;
inline constexpr int TITLE_BAR_BUTTON_SPACING = Geometry::TWO_PIXELS;
inline constexpr int EDITOR_TOP_BAR_LEFT_INSET = 5;
inline constexpr int EDITOR_TOP_BAR_RIGHT_BUTTON_SPACING = Geometry::TWO_PIXELS;
inline constexpr int EDITOR_TOP_BAR_SEPARATOR_HEIGHT = Geometry::EIGHTEEN_PIXELS;
inline constexpr int WINDOW_CORNER_RADIUS = Geometry::TEN_PIXELS;

inline constexpr int FRAMELESS_PANEL_RESIZE_BORDER = Geometry::FOUR_PIXELS;
inline constexpr int FRAMELESS_PANEL_MINIMUM_WIDTH = Geometry::TWO_HUNDRED_SIXTY_PIXELS;
inline constexpr int FRAMELESS_PANEL_MINIMUM_HEIGHT = 180;
inline constexpr int FRAMELESS_PANEL_DEFAULT_WIDTH = Geometry::FOUR_HUNDRED_TWENTY_PIXELS;
inline constexpr int FRAMELESS_PANEL_DEFAULT_HEIGHT = Geometry::THREE_HUNDRED_TWENTY_PIXELS;
inline constexpr int FRAMELESS_PANEL_LAYOUT_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int FRAMELESS_PANEL_TITLE_BAR_HEIGHT = Geometry::THIRTY_TWO_PIXELS;
inline constexpr int FRAMELESS_PANEL_SEPARATOR_HEIGHT = Geometry::ONE_PIXEL;
inline constexpr int FRAMELESS_PANEL_TITLE_LEFT_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int FRAMELESS_PANEL_TITLE_SPACING = Geometry::FOUR_PIXELS;
inline constexpr int FRAMELESS_PANEL_CLOSE_BUTTON_SIZE = Geometry::THIRTY_TWO_PIXELS;
inline constexpr int FRAMELESS_PANEL_RADIUS = Geometry::TEN_PIXELS;
}  // namespace UI::Metrics::Window

#endif  // OURPAINT_UI_METRICS_WINDOW_H
