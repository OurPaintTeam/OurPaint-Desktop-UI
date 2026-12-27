#ifndef OURPAINT_UI_METRICS_TYPOGRAPHY_H
#define OURPAINT_UI_METRICS_TYPOGRAPHY_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Typography {
// Qt logical font pixel sizes.
inline constexpr int FONT_BODY_PIXEL_SIZE = 14;
inline constexpr int FONT_NAVIGATION_PIXEL_SIZE = Geometry::TWELVE_PIXELS;
inline constexpr int FONT_TOOLTIP_PIXEL_SIZE = 12;
inline constexpr int FONT_SECTION_TITLE_PIXEL_SIZE = 18;
inline constexpr int FONT_DISPLAY_TITLE_PIXEL_SIZE = 26;
}  // namespace UI::Metrics::Typography

#endif  // OURPAINT_UI_METRICS_TYPOGRAPHY_H
