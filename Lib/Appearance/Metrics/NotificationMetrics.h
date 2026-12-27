#ifndef OURPAINT_UI_METRICS_NOTIFICATIONS_H
#define OURPAINT_UI_METRICS_NOTIFICATIONS_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Notifications {
// Notification toast geometry in Qt logical pixels.
inline constexpr int NOTIFICATION_WIDTH = Geometry::THREE_HUNDRED_SIXTY_PIXELS;
inline constexpr int NOTIFICATION_MINIMUM_HEIGHT = Geometry::FIFTY_FOUR_PIXELS;
inline constexpr int NOTIFICATION_MAXIMUM_HEIGHT = Geometry::ONE_HUNDRED_SIXTY_PIXELS;
inline constexpr int NOTIFICATION_HORIZONTAL_INSET = Geometry::FOURTEEN_PIXELS;
inline constexpr int NOTIFICATION_VERTICAL_INSET = Geometry::TEN_PIXELS;
inline constexpr int NOTIFICATION_RADIUS = Geometry::TEN_PIXELS;

inline constexpr int NOTIFICATION_CORNER_MARGIN = Geometry::EIGHTEEN_PIXELS;
}  // namespace UI::Metrics::Notifications

#endif  // OURPAINT_UI_METRICS_NOTIFICATIONS_H
