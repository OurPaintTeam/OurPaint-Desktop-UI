#include <OurPaint/UI/UIManager.h>

#include <QApplication>
#include <QWidget>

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
        if (!untouched()) {
            return 1;
        }
    }
    return untouched() ? 0 : 1;
}
