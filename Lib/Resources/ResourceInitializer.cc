#include "ResourceInitializer.h"

#include <QResource>

#include <mutex>

// Q_INIT_RESOURCE must resolve the generated symbols in the global namespace.
static void registerResources() {
    Q_INIT_RESOURCE(Resources_icons);
#ifndef OURPAINT_WASM
    Q_INIT_RESOURCE(Resources_light_editor);
#endif
    Q_INIT_RESOURCE(Resources_videos);
    Q_INIT_RESOURCE(Resources_fonts);
    Q_INIT_RESOURCE(Resources_translations);
}

void UI::initializeResources() {
    static std::once_flag registration;
    std::call_once(registration, registerResources);
}
