#include "AppTheme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QToolTip>

#include "../Resources/ResourceInitializer.h"
#include "AppStyle.h"
#include "Metrics/TypographyMetrics.h"
#include "OurPaintStyle.generated.h"

namespace {
QString loadInterfaceFont() {
    UI::initializeResources();
    const int regular = QFontDatabase::addApplicationFont(QStringLiteral(":/OurPaint/Fonts/Inter-Regular.ttf"));
    const int semiBold = QFontDatabase::addApplicationFont(QStringLiteral(":/OurPaint/Fonts/Inter-SemiBold.ttf"));
    if (regular >= 0 && semiBold >= 0) {
        const auto families = QFontDatabase::applicationFontFamilies(regular);
        if (!families.isEmpty()) {
            return families.first();
        }
    }
    qWarning("Inter could not be loaded. Using the default UI font.");
    return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family();
}
}  // namespace

void UI::AppTheme::applyTo(QApplication& application, const ThemeVariant variant) {
    const auto& colors = palette(variant);
    if (auto* style = dynamic_cast<AppStyle*>(application.style())) {
        if (style->currentPalette_ != &colors) {
            style->icons_.paletteChanged();
        }
        style->currentPalette_ = &colors;
    } else {
        application.setStyle(new AppStyle(colors));
    }

    const QPalette qtPalette = colors.toQPalette();
    application.setPalette(qtPalette);
    application.setFont(font(TypographyRole::Body));
    QToolTip::setPalette(qtPalette);
    QToolTip::setFont(font(TypographyRole::ToolTip));
}

const UI::ButtonStyle& UI::AppTheme::buttonStyle(ButtonVariant variant) {
    switch (variant) {
        case ButtonVariant::Path:
            return Generated::pathButton;
        case ButtonVariant::SettingsPath:
            return Generated::settingsPathButton;
    }
    qFatal("Unknown button variant");
}

const UI::ThemePalette& UI::AppTheme::palette(const ThemeVariant variant) {
    switch (variant) {
        case ThemeVariant::Main:
            return Generated::paletteMain();
        case ThemeVariant::Dark:
            return Generated::paletteDark();
        case ThemeVariant::Light:
            return Generated::paletteLight();
    }
    qFatal("Unknown theme variant");
}

const UI::ThemePalette& UI::AppTheme::currentPalette() {
    if (const auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        if (const auto* style = dynamic_cast<const AppStyle*>(app->style())) {
            return *style->currentPalette_;
        }
    }
    return Generated::paletteDark();
}

QFont UI::AppTheme::font(const TypographyRole role) {
    static const QString FAMILY = loadInterfaceFont();
    QFont font(FAMILY);
    switch (role) {
        case TypographyRole::Body:
            font.setPixelSize(Metrics::Typography::FONT_BODY_PIXEL_SIZE);
            break;
        case TypographyRole::NavigationLabel:
            font.setPixelSize(Metrics::Typography::FONT_NAVIGATION_PIXEL_SIZE);
            break;
        case TypographyRole::ToolTip:
            font.setPixelSize(Metrics::Typography::FONT_TOOLTIP_PIXEL_SIZE);
            break;
        case TypographyRole::SectionTitle:
            font.setPixelSize(Metrics::Typography::FONT_SECTION_TITLE_PIXEL_SIZE);
            font.setWeight(QFont::DemiBold);
            break;
        case TypographyRole::DisplayTitle:
            font.setPixelSize(Metrics::Typography::FONT_DISPLAY_TITLE_PIXEL_SIZE);
            font.setWeight(QFont::DemiBold);
            break;
    }
    return font;
}

QColor UI::ThemePalette::color(const ThemeColorRole role) const {
    switch (role) {
        case ThemeColorRole::RenderBackground:
            return renderBackground;
        case ThemeColorRole::PanelBackground:
            return panelBackground;
        case ThemeColorRole::ToolNavigationBackground:
            return toolNavigationBackground;
        case ThemeColorRole::StatisticsBackground:
            return statisticsBackground;
        case ThemeColorRole::DocumentTabsBackground:
            return documentTabsBackground;
        case ThemeColorRole::ToolsBackground:
            return toolsBackground;
    }
    qFatal("Unknown theme color role");
}

QPalette UI::ThemePalette::toQPalette() const {
    QPalette palette;
    palette.setColor(QPalette::Window, mainWidgetBackground);
    palette.setColor(QPalette::WindowText, primaryText);
    palette.setColor(QPalette::Base, panelBackground);
    palette.setColor(QPalette::AlternateBase, workspaceBackground);
    palette.setColor(QPalette::ToolTipBase, mainWidgetBackground);
    palette.setColor(QPalette::ToolTipText, primaryText);
    palette.setColor(QPalette::Text, primaryText);
    palette.setColor(QPalette::Button, surface);
    palette.setColor(QPalette::ButtonText, primaryText);
    palette.setColor(QPalette::BrightText, highlightedText);
    palette.setColor(QPalette::Highlight, accent);
    palette.setColor(QPalette::HighlightedText, highlightedText);
    palette.setColor(QPalette::Link, accent);
    palette.setColor(QPalette::LinkVisited, accent);
    palette.setColor(QPalette::PlaceholderText, secondaryText);
    palette.setColor(QPalette::Light, surfaceHover);
    palette.setColor(QPalette::Midlight, panelSeparator);
    palette.setColor(QPalette::Mid, surfacePressed);
    palette.setColor(QPalette::Dark, mainWidgetBackground);
    palette.setColor(QPalette::Shadow, shadow);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, accent);
#endif
    palette.setColor(QPalette::Disabled, QPalette::WindowText, disabledText);
    palette.setColor(QPalette::Disabled, QPalette::Button, disabledSurface);
    palette.setColor(QPalette::Disabled, QPalette::Text, disabledText);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, disabledText);
    palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, disabledText);
    return palette;
}
