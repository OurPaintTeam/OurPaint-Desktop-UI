#include "Render/ViewportWindow.h"

#include <Appearance/AppTheme.h>
#include <Application/UIManager.h>
#include <Documents/DocumentInfo.h>

#include <QApplication>

#include <optional>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("OurPaintTeam"));
    app.setApplicationName(QStringLiteral("OurPaint"));

    UI::AppTheme::applyTo(app, UI::ThemeVariant::Main);

    UI::UIManager uiManager;
    uiManager.setMainEditorWindowRender(new Render::ViewportWindow);
    uiManager.createDocumentTab({1, {}, QStringLiteral("Web preview"), std::nullopt});

    return app.exec();
}
