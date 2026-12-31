#ifndef OURPAINT_UI_METRICS_MENUS_H
#define OURPAINT_UI_METRICS_MENUS_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Menus {
// Menu and tooltip geometry in Qt logical pixels, plus menu visual settings.
inline constexpr int MENU_RADIUS = 10;

inline constexpr int CONSTRAINT_TOOLTIP_WIDTH = Geometry::THREE_HUNDRED_EIGHTY_PIXELS;
inline constexpr int CONSTRAINT_TOOLTIP_HEIGHT = Geometry::ONE_HUNDRED_EIGHT_PIXELS;
inline constexpr int CONSTRAINT_TOOLTIP_PREVIEW_WIDTH = Geometry::ONE_HUNDRED_EIGHT_PIXELS;
inline constexpr int CONSTRAINT_TOOLTIP_PREVIEW_HEIGHT = Geometry::EIGHTY_FOUR_PIXELS;
inline constexpr int CONSTRAINT_TOOLTIP_OFFSET = Geometry::EIGHT_PIXELS;

inline constexpr int CONSTRAINT_TOOLTIP_ICON_SIZE = 64;

inline constexpr int MENU_HORIZONTAL_INSET = Geometry::TWO_PIXELS;
inline constexpr int MENU_VERTICAL_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int MENU_ITEM_MINIMUM_HEIGHT = Geometry::THIRTY_PIXELS;
inline constexpr int MENU_TOOL_ITEM_MINIMUM_HEIGHT = 34;
inline constexpr int MENU_SEPARATOR_HEIGHT = 9;
inline constexpr int MENU_FILE_TEXT_WIDTH_EXTRA = Geometry::EIGHT_PIXELS;
inline constexpr int MENU_TOOL_ITEM_VERTICAL_TEXT_INSET = Geometry::FOURTEEN_PIXELS;
inline constexpr int MENU_ITEM_VERTICAL_TEXT_INSET = Geometry::TEN_PIXELS;
inline constexpr int MENU_BUTTON_TEXT_LEFT_INSET = Geometry::TWELVE_PIXELS;
inline constexpr int MENU_SEPARATOR_HORIZONTAL_INSET = Geometry::TEN_PIXELS;
inline constexpr int MENU_HOVER_HORIZONTAL_INSET = Geometry::TWO_PIXELS;
inline constexpr int MENU_HOVER_VERTICAL_INSET = Geometry::ONE_PIXEL;
inline constexpr int MENU_ICON_LEFT_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int MENU_FILE_ICON_SIZE = Geometry::SIXTEEN_PIXELS;
inline constexpr int MENU_RECENT_FILES_ICON_SIZE = Geometry::TWELVE_PIXELS;
inline constexpr int MENU_ICON_SIZE = Geometry::TWENTY_PIXELS;
inline constexpr int MENU_ICON_VERTICAL_INSET = Geometry::TEN_PIXELS;
inline constexpr int MENU_TEXT_LEFT_INSET = Geometry::THIRTY_SIX_PIXELS;
inline constexpr int TAB_CONTEXT_MENU_TEXT_LEFT_INSET = Geometry::TWELVE_PIXELS;
inline constexpr int MENU_FILE_TEXT_LEFT_INSET = Geometry::THIRTY_PIXELS;
inline constexpr int MENU_TEXT_RIGHT_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int MENU_TEXT_WIDTH_EXTRA = MENU_TEXT_LEFT_INSET + MENU_TEXT_RIGHT_INSET;
inline constexpr int TAB_CONTEXT_MENU_TEXT_WIDTH_EXTRA = TAB_CONTEXT_MENU_TEXT_LEFT_INSET + MENU_TEXT_RIGHT_INSET;
inline constexpr int MENU_FILE_TEXT_RIGHT_INSET = Geometry::ZERO_INSET;
inline constexpr int MENU_SHORTCUT_GAP = Geometry::FOUR_PIXELS;
inline constexpr int MENU_FILE_SHORTCUT_GAP = Geometry::TEN_PIXELS;
inline constexpr int MENU_SHORTCUT_FONT_MINIMUM_SIZE = Geometry::TEN_PIXELS;
inline constexpr int MENU_SHORTCUT_FONT_SIZE_REDUCTION = Geometry::ONE_PIXEL;

inline constexpr int MENU_EXPORT_TEXT_LEFT_INSET = MENU_ICON_LEFT_INSET;
inline constexpr int MENU_EXPORT_TEXT_RIGHT_INSET = MENU_TEXT_RIGHT_INSET;
inline constexpr int MENU_EXPORT_TEXT_WIDTH_EXTRA = MENU_EXPORT_TEXT_LEFT_INSET + MENU_EXPORT_TEXT_RIGHT_INSET;
inline constexpr int MENU_SUBMENU_INDICATOR_SIZE = Geometry::SIXTEEN_PIXELS;
inline constexpr int MENU_SUBMENU_INDICATOR_RIGHT_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int MENU_SUBMENU_INDICATOR_TEXT_GAP = Geometry::FOUR_PIXELS;
inline constexpr int MENU_SUBMENU_INDICATOR_VISIBLE_RIGHT_SHIFT = Geometry::FIVE_PIXELS;
inline constexpr int MENU_SUBMENU_INDICATOR_SPACE = MENU_SUBMENU_INDICATOR_RIGHT_INSET + MENU_SUBMENU_INDICATOR_SIZE + MENU_SUBMENU_INDICATOR_TEXT_GAP;
inline constexpr double MENU_SHORTCUT_OPACITY_MULTIPLIER = 0.55;
inline constexpr int MENU_INDICATOR_RIGHT_INSET = Geometry::FOUR_PIXELS;
inline constexpr int MENU_INDICATOR_BOTTOM_INSET = Geometry::ONE_PIXEL;
inline constexpr int MENU_INDICATOR_HALF_WIDTH = Geometry::THREE_PIXELS;
inline constexpr int MENU_INDICATOR_TIP_INSET = Geometry::FOUR_PIXELS;
inline constexpr int MENU_INDICATOR_TIP_BOTTOM_INSET = Geometry::TWO_PIXELS;
inline constexpr int MENU_INDICATOR_WIDTH = Geometry::EIGHTEEN_PIXELS;
inline constexpr int MENU_INDICATOR_HEIGHT = Geometry::EIGHTEEN_PIXELS;
}  // namespace UI::Metrics::Menus

#endif  // OURPAINT_UI_METRICS_MENUS_H
