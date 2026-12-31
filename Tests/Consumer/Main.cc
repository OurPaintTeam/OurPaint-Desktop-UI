#include <OurPaint/UI/UIManager.h>

#include <QApplication>
#include <QIcon>
#include <QWidget>

#ifdef OURPAINT_WASM
#include <emscripten.h>
#endif

int main(int argc, char **argv) {
    QApplication host(argc, argv);
    QWidget sibling;
    const auto palette = sibling.palette();
    const auto font = sibling.font();
    const auto *style = sibling.style();
    const auto untouched = [&] { return sibling.style() == style && sibling.palette() == palette && sibling.font() == font; };
    {
        UI::UIManager manager;
        QObject::connect(&manager, &UI::UIManager::actionRequested, &manager, [](const UI::ActionRequest &) {});
        manager.setStartPageDocuments({{QStringLiteral("Drawing"), QStringLiteral("/drawing.ourp")}});
        const QIcon logo(QStringLiteral(":/OurPaint/Icons/Logo/Logo.svg"));
        if (logo.pixmap(24, 24).isNull()) {
            return 2;
        }
        if (!untouched()) {
            return 1;
        }
    }
    if (!untouched()) {
        return 1;
    }
#ifdef OURPAINT_WASM
    emscripten_run_script("document.documentElement.dataset.ourpaint = 'ready'");
#endif
    return 0;
}
