#ifndef OURPAINT_UI_WINDOWPLATFORM_H
#define OURPAINT_UI_WINDOWPLATFORM_H

#include <QGuiApplication>

namespace UI {
    inline bool usesWayland() {
        return QGuiApplication::platformName().startsWith(QStringLiteral("wayland"));
    }
}

#endif // OURPAINT_UI_WINDOWPLATFORM_H
