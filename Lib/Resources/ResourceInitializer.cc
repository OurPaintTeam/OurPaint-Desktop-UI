#include "ResourceInitializer.h"

#include <QResource>
#include <mutex>

// Q_INIT_RESOURCE must resolve the generated symbols in the global namespace.
static void registerResources() {
    Q_INIT_RESOURCE(Resources_icons);
    Q_INIT_RESOURCE(Resources_videos);
    Q_INIT_RESOURCE(Resources_fonts);
    Q_INIT_RESOURCE(Resources_translations);
}

void UI::initializeResources() {
    static std::once_flag registration;
    std::call_once(registration, registerResources);
}

QIcon UI::maskIcon(const QString &resourcePath) {
    QIcon result(resourcePath);
    result.setIsMask(true);
    return result;
}
