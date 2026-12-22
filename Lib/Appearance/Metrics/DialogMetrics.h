#ifndef OURPAINT_UI_METRICS_DIALOGS_H
#define OURPAINT_UI_METRICS_DIALOGS_H

#include "GeometryMetrics.h"

namespace UI::Metrics::Dialogs {
// Modal dialogs and their controls in Qt logical pixels, except explicitly named counts.
inline constexpr int MODAL_PANEL_INSET_LEFT = Geometry::SIXTEEN_PIXELS;
inline constexpr int MODAL_PANEL_INSET_TOP = Geometry::TWELVE_PIXELS;
inline constexpr int MODAL_PANEL_INSET_RIGHT = Geometry::SIXTEEN_PIXELS;
inline constexpr int MODAL_PANEL_INSET_BOTTOM = Geometry::FOURTEEN_PIXELS;
inline constexpr int MODAL_PANEL_SPACING = Geometry::ITEM_SPACING;
inline constexpr int MODAL_BUTTON_MINIMUM_WIDTH = Geometry::SEVENTY_SIX_PIXELS;
inline constexpr int DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT = 140;
inline constexpr int FILE_ASSOCIATION_PANEL_HEIGHT = Geometry::ONE_HUNDRED_EIGHTY_PIXELS;
inline constexpr int SAVE_AS_DIALOG_WIDTH = 520;
inline constexpr int SAVE_AS_DIALOG_HEIGHT = Geometry::TWO_HUNDRED_TEN_PIXELS;
inline constexpr int SAVE_DIALOG_WIDTH = Geometry::FOUR_HUNDRED_TWENTY_PIXELS;
inline constexpr int SAVE_DIALOG_HEIGHT = 190;
inline constexpr int DOWNLOAD_DIALOG_HEIGHT = 160;
inline constexpr int SAVE_DIALOG_PATH_BUTTON_SIZE = Geometry::THIRTY_FOUR_PIXELS;
inline constexpr int SAVE_DIALOG_PATH_SPACING = Geometry::SIX_PIXELS;
inline constexpr int SAVE_DIALOG_VERTICAL_SPACING = Geometry::FOUR_PIXELS;
inline constexpr int UNSAVED_CHANGES_DIALOG_WIDTH = Geometry::THREE_HUNDRED_EIGHTY_PIXELS;
inline constexpr int UNSAVED_CHANGES_DIALOG_HEIGHT = Geometry::ONE_HUNDRED_SIXTY_PIXELS;
inline constexpr int UNSAVED_CHANGES_CONTENT_SPACING = Geometry::SIX_PIXELS;
inline constexpr int PARAMETER_DIALOG_WIDTH = Geometry::THREE_HUNDRED_SIXTY_PIXELS;
inline constexpr int PARAMETER_DIALOG_HEIGHT = 170;
inline constexpr int PARAMETER_INPUT_MAX_LENGTH = 32;

inline constexpr int FILE_ASSOCIATION_CHECKBOX_CONTROL_SIZE = Geometry::TWENTY_EIGHT_PIXELS;
inline constexpr int FILE_ASSOCIATION_CHECKBOX_INDICATOR_SIZE = Geometry::TWENTY_PIXELS;
}  // namespace UI::Metrics::Dialogs

#endif  // OURPAINT_UI_METRICS_DIALOGS_H
