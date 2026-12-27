#ifndef OURPAINT_UI_METRICS_STARTPAGE_H
#define OURPAINT_UI_METRICS_STARTPAGE_H

#include "GeometryMetrics.h"

namespace UI::Metrics::StartPage {
// Start page and document browser geometry in Qt logical pixels.
inline constexpr int START_PAGE_DOCUMENT_LOADER_WIDTH = 360;
inline constexpr int START_PAGE_WELCOME_INSET = Geometry::TWELVE_PIXELS;
inline constexpr int START_PAGE_WELCOME_SPACING = Geometry::TEN_PIXELS;
inline constexpr int START_PAGE_WELCOME_LOGO_SIZE = 82;

inline constexpr int DOCUMENT_LOADER_INSET = Geometry::TEN_PIXELS;
inline constexpr int DOCUMENT_LOADER_TITLE_LEFT_INSET = Geometry::SIX_PIXELS;
inline constexpr int DOCUMENT_LOADER_TITLE_TOP_INSET = Geometry::SIX_PIXELS;
inline constexpr int DOCUMENT_LOADER_TITLE_BOTTOM_INSET = Geometry::FOUR_PIXELS;
inline constexpr int DOCUMENT_LOADER_INPUT_HEIGHT = Geometry::THIRTY_TWO_PIXELS;
inline constexpr int DOCUMENT_LOADER_BUTTON_SIZE = Geometry::THIRTY_TWO_PIXELS;
inline constexpr int DOCUMENT_LOADER_BUTTON_ICON_SIZE = Geometry::TWENTY_PIXELS;
inline constexpr int DOCUMENT_LOADER_SEPARATOR_HEIGHT = Geometry::ONE_PIXEL;
inline constexpr int DOCUMENT_LIST_SCROLLBAR_WIDTH = Geometry::TWELVE_PIXELS;
inline constexpr int DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH = Geometry::EIGHT_PIXELS;
inline constexpr int DOCUMENT_LIST_SCROLLBAR_THUMB_WIDTH = Geometry::SIX_PIXELS;
inline constexpr int DOCUMENT_LIST_SCROLLBAR_MIN_THUMB_LENGTH = Geometry::TWENTY_EIGHT_PIXELS;
inline constexpr int DOCUMENT_LIST_SCROLLBAR_RADIUS = Geometry::FOUR_PIXELS;

inline constexpr int DOCUMENT_FILE_INSET_LEFT = Geometry::TEN_PIXELS;
inline constexpr int DOCUMENT_FILE_INSET_TOP = Geometry::EIGHT_PIXELS;
inline constexpr int DOCUMENT_FILE_INSET_RIGHT = Geometry::EIGHT_PIXELS;
inline constexpr int DOCUMENT_FILE_INSET_BOTTOM = Geometry::EIGHT_PIXELS;
inline constexpr int DOCUMENT_FILE_ACTION_BUTTON_SIZE = Geometry::TWENTY_EIGHT_PIXELS;
inline constexpr int DOCUMENT_FILE_ACTION_ICON_SIZE = Geometry::SIXTEEN_PIXELS;
}  // namespace UI::Metrics::StartPage

#endif  // OURPAINT_UI_METRICS_STARTPAGE_H
