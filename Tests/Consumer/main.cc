#include <Application/UIManager.h>

#include <QApplication>
#include <QCoreApplication>
#include <QIcon>

#include <cstdlib>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    UI::UIManager ui;
#ifdef OURPAINT_WASM
    ui.showEditor();
#else
    ui.showStartPage();
#endif

    const QIcon logo(QStringLiteral(":/OurPaint/Icons/EditorTopBar/Logo.svg"));
    if (logo.pixmap(24, 24).isNull()) {
        qCritical("The library's SVG resource could not be loaded.");
        return EXIT_FAILURE;
    }
    if (!ui.setLanguage(UI::UiLanguage::Russian) ||
        QCoreApplication::translate("UI", "Undo") != QStringLiteral("Отменить")) {
        qCritical("The library's Russian translation could not be loaded.");
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
