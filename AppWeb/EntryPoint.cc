#include "Application/WebController.h"

#include <Appearance/AppTheme.h>

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("OurPaintTeam"));
    app.setApplicationName(QStringLiteral("OurPaint"));
    app.setWindowIcon(QIcon(QStringLiteral(":/OurPaint/Icons/Logo/Logo.svg")));

    UI::AppTheme::applyTo(app, UI::ThemeVariant::Main);

    AppUI::WebController controller;
    controller.start();

    return app.exec();
}
