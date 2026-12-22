#ifndef OURPAINT_UI_METRICS_SETTINGS_H
#define OURPAINT_UI_METRICS_SETTINGS_H

#include "DialogMetrics.h"
#include "GeometryMetrics.h"
#include "StartPageMetrics.h"

namespace UI::Metrics::Settings {
// Settings controls and painting geometry in Qt logical pixels, except named ratios.
inline constexpr int SETTINGS_PANEL_WIDTH = 640;
inline constexpr int SETTINGS_PANEL_HEIGHT = 450;
inline constexpr int SETTINGS_CATEGORY_MINIMUM_WIDTH = 120;
inline constexpr int SETTINGS_CATEGORY_BUTTON_MINIMUM_HEIGHT = Geometry::THIRTY_PIXELS;
inline constexpr int SETTINGS_PATH_BUTTON_SIZE = Dialogs::SAVE_DIALOG_PATH_BUTTON_SIZE;
inline constexpr int SETTINGS_PATH_ICON_SIZE = StartPage::DOCUMENT_LOADER_BUTTON_ICON_SIZE;
inline constexpr int SETTINGS_SLIDER_MINIMUM_HEIGHT = Geometry::TWENTY_TWO_PIXELS;
inline constexpr int SETTINGS_NUMERIC_INPUT_WIDTH = 68;
inline constexpr int SETTINGS_COMBO_MAXIMUM_WIDTH = Geometry::ONE_HUNDRED_SIXTY_PIXELS;
inline constexpr int SETTINGS_SECTION_INSET = Geometry::SIX_PIXELS;
inline constexpr int SETTINGS_SECTION_SPACING = Geometry::SIX_PIXELS;
inline constexpr int SETTINGS_ROW_SPACING = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_FORM_TOP_INSET = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_FORM_BOTTOM_INSET = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_FORM_HORIZONTAL_SPACING = Geometry::EIGHT_PIXELS;
inline constexpr int SETTINGS_FORM_VERTICAL_SPACING = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_NESTED_LEFT_INSET = Geometry::TWELVE_PIXELS;
inline constexpr int SETTINGS_CONSTRAINT_COLUMN_SPACING = Geometry::EIGHT_PIXELS;
inline constexpr int SETTINGS_CARD_RADIUS = Geometry::EIGHT_PIXELS;
inline constexpr int SETTINGS_CARD_INSET = Geometry::TEN_PIXELS;
inline constexpr int SETTINGS_CHECKBOX_CARD_HEIGHT = Geometry::TWENTY_EIGHT_PIXELS;
inline constexpr int SETTINGS_CHECKBOX_HORIZONTAL_INSET = Geometry::TEN_PIXELS;

inline constexpr int SETTINGS_INPUT_RADIUS = Geometry::FIVE_PIXELS;
inline constexpr int SETTINGS_INDICATOR_SIZE = Geometry::SIXTEEN_PIXELS;

inline constexpr int SETTINGS_INDICATOR_RADIUS = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_CATEGORY_INDICATOR_TOP_INSET = 7;
inline constexpr int SETTINGS_CATEGORY_INDICATOR_WIDTH = Geometry::THREE_PIXELS;
inline constexpr int SETTINGS_CATEGORY_INDICATOR_RADIUS = Geometry::TWO_PIXELS;
inline constexpr int SETTINGS_CATEGORY_INDICATOR_BOTTOM_INSET = Geometry::FOURTEEN_PIXELS;
inline constexpr int SETTINGS_INDICATOR_HALF_SIZE = SETTINGS_INDICATOR_SIZE / 2;
inline constexpr int SETTINGS_CHECK_MARK_INSET_START = 3;
inline constexpr int SETTINGS_CHECK_MARK_INSET_END = Geometry::FOUR_PIXELS;
inline constexpr int SETTINGS_CHECK_MARK_SECOND_POINT = 6;
inline constexpr double SETTINGS_CHECK_MARK_FIRST_POINT_OFFSET = 3.5;
inline constexpr double SETTINGS_CHECK_MARK_SECOND_POINT_OFFSET = 6.5;
inline constexpr double SETTINGS_CHECK_MARK_HORIZONTAL_END_INSET = 3.0;
inline constexpr double SETTINGS_CHECK_MARK_VERTICAL_INSET = 4.0;
inline constexpr double SETTINGS_CHECK_MARK_STROKE_WIDTH = 1.8;
inline constexpr double SETTINGS_BORDER_HALF_PIXEL = Geometry::HALF_PIXEL;
inline constexpr int SETTINGS_BORDER_STROKE_WIDTH = Geometry::ONE_PIXEL;
inline constexpr double COMBO_ARROW_HALF_WIDTH = 3.5;
inline constexpr double COMBO_ARROW_HALF_HEIGHT = 1.5;
inline constexpr double COMBO_BORDER_STROKE_WIDTH = 1.5;
inline constexpr int SETTINGS_SLIDER_GROOVE_TOP_INSET = Geometry::TWO_PIXELS;
inline constexpr int SETTINGS_BUTTON_RADIUS = Geometry::SIX_PIXELS;
inline constexpr int SETTINGS_INPUT_LEFT_INSET = Geometry::SIX_PIXELS;
inline constexpr int SETTINGS_INPUT_TOP_INSET = Geometry::TWO_PIXELS;
inline constexpr int SETTINGS_INPUT_RIGHT_INSET = Geometry::TWO_PIXELS;
inline constexpr int SETTINGS_INPUT_BOTTOM_INSET = Geometry::TWO_PIXELS;
inline constexpr int SETTINGS_SLIDER_GROOVE_HEIGHT = Geometry::FIVE_PIXELS;
inline constexpr int SETTINGS_SLIDER_HANDLE_HEIGHT = Geometry::FIFTEEN_PIXELS;
inline constexpr int SETTINGS_SLIDER_HANDLE_CENTER_OFFSET = Geometry::SEVEN_PIXELS;
inline constexpr int SETTINGS_SLIDER_TRACK_HEIGHT = Geometry::FOUR_PIXELS;
inline constexpr double SETTINGS_SLIDER_TRACK_RADIUS_RATIO = 0.5;
inline constexpr int SETTINGS_SLIDER_DOT_RADIUS = Geometry::SIX_PIXELS;
inline constexpr int SETTINGS_SLIDER_HANDLE_LENGTH = Geometry::SIXTEEN_PIXELS;
}  // namespace UI::Metrics::Settings

#endif  // OURPAINT_UI_METRICS_SETTINGS_H
