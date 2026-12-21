#ifndef OURPAINT_UI_OBJECTNAME_H
#define OURPAINT_UI_OBJECTNAME_H

#include <QString>

namespace UI::ObjectName {
// Stable names for non-widget Qt objects used in lookup and diagnostics.
inline const QString FIRST_FRAME_TIMEOUT = QStringLiteral("ui.window.firstFrameTimeout");
}  // namespace UI::ObjectName

#endif  // OURPAINT_UI_OBJECTNAME_H
