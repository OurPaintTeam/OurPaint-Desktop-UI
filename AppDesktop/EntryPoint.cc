#include <Application/ProjectFileAssociationManager.h>
#include <Application/UIController.h>

#include <Appearance/AppTheme.h>
#include <Diagnostics/ApplicationLogger.h>

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("OurPaintTeam"));
    app.setApplicationName(QStringLiteral("OurPaint"));

    UI::ApplicationLogger logger;
    if (!logger.install()) {
        qWarning("Application log file could not be opened.");
    }
    UI::ApplicationLogger::write(UI::LogLevel::Info, UI::LogCategory::Startup, nullptr,
                                 QStringLiteral("Application startup"));

    UI::AppTheme::applyTo(app, UI::ThemeVariant::Main);
    app.setWindowIcon(QIcon(QStringLiteral(":/OurPaint/Icons/Logo/Logo.svg")));
    AppUI::UIController controller;
    controller.start();
    AppUI::ProjectFileAssociationManager associationManager;
    associationManager.start(AppUI::ProjectFileAssociationManager::PromptMode::Always);
    return QApplication::exec();
}
