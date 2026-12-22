#ifndef OURPAINT_UI_METRICS_WORKSPACE_H
#define OURPAINT_UI_METRICS_WORKSPACE_H

#include "GeometryMetrics.h"
#include "StartPageMetrics.h"

namespace UI::Metrics::Workspace {
// Editor workspace, render-host insets, and panel layout in Qt logical pixels.
inline constexpr int WORKSPACE_PAGE_INSET = 3;
inline constexpr int STATISTICS_PANEL_HEIGHT = 20;

inline constexpr int WORKSPACE_CONTROL_HORIZONTAL_INSET = 10;
inline constexpr int RENDER_HOST_OUTER_INSET = 10;
inline constexpr int WORKSPACE_RADIUS = 10;

inline constexpr int CONSOLE_SCROLLBAR_EXTENT = StartPage::DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH;

inline constexpr int ABOUT_PANEL_WIDTH = Geometry::FOUR_HUNDRED_TWENTY_PIXELS;
inline constexpr int ABOUT_PANEL_HEIGHT = Geometry::THREE_HUNDRED_PIXELS;
inline constexpr int CONSOLE_PANEL_MINIMUM_WIDTH = Geometry::FOUR_HUNDRED_TWENTY_PIXELS;
inline constexpr int CONSOLE_PANEL_MINIMUM_HEIGHT = Geometry::TWO_HUNDRED_FIFTY_PIXELS;
inline constexpr int CONSOLE_PANEL_WIDTH = Geometry::SIX_HUNDRED_FORTY_PIXELS;
inline constexpr int CONSOLE_EDITOR_INSET = Geometry::EIGHT_PIXELS;
inline constexpr int CONSOLE_EDITOR_PADDING = Geometry::EIGHT_PIXELS;
inline constexpr int CONSOLE_EDITOR_BORDER_WIDTH = Geometry::ONE_PIXEL;
inline constexpr int CONSOLE_EDITOR_RADIUS = Geometry::SIX_PIXELS;
inline constexpr int CONSTRUCTION_TREE_PANEL_WIDTH = Geometry::THREE_HUNDRED_FORTY_PIXELS;
inline constexpr int CONSTRUCTION_TREE_PANEL_HEIGHT = 500;
inline constexpr int CONSTRUCTION_TREE_INDENT = Geometry::ITEM_SPACING * 2;
inline constexpr int CONSTRUCTION_TREE_NAME_COLUMN_WIDTH = 160;
inline constexpr int CONSTRUCTION_TREE_DEFAULT_EXPANSION_DEPTH = 1;

inline constexpr int ABOUT_DIALOG_WIDTH = ABOUT_PANEL_WIDTH;
inline constexpr int ABOUT_DIALOG_HEIGHT = ABOUT_PANEL_HEIGHT;

inline constexpr int EDITOR_PANEL_ABOUT_RIGHT_INSET = Geometry::TWENTY_FOUR_PIXELS;
inline constexpr int EDITOR_PANEL_ABOUT_TOP_INSET = 120;
inline constexpr int EDITOR_PANEL_CONSOLE_RIGHT_INSET = Geometry::EIGHTY_PIXELS;
inline constexpr int EDITOR_PANEL_CONSOLE_TOP_INSET = 120;
inline constexpr int EDITOR_PANEL_TREE_RIGHT_INSET = 370;
inline constexpr int EDITOR_PANEL_TREE_TOP_INSET = 72;
inline constexpr int EDITOR_PANEL_SETTINGS_RIGHT_INSET = Geometry::TWENTY_FOUR_PIXELS;
inline constexpr int EDITOR_PANEL_SETTINGS_TOP_INSET = 72;
}  // namespace UI::Metrics::Workspace

#endif  // OURPAINT_UI_METRICS_WORKSPACE_H
