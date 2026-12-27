#include "AppTheme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QToolTip>

#include "../Resources/ResourceInitializer.h"
#include "AppStyle.h"
#include "Metrics/TypographyMetrics.h"

namespace {
const QColor TRANSPARENT = QColor(0, 0, 0, 0);

const UI::ThemePalette& mainPalette() {
    static const UI::ThemePalette PALETTE{.mainWidgetBackground = QColor(QStringLiteral("#494850")),
                                          .panelBackground = QColor(QStringLiteral("#3D3C44")),
                                          .panelBorder = QColor(QStringLiteral("#716B76")),
                                          .panelSeparator = QColor(QStringLiteral("#716B76")),
                                          .workspaceBackground = QColor(QStringLiteral("#978897")),
                                          .renderBackground = QColor(Qt::white),
                                          .gridLine = QColor(120, 120, 120, 64),
                                          .toolNavigationBackground = TRANSPARENT,
                                          .toolNavigationWithTabsBackground = QColor(QStringLiteral("#978897")),
                                          .statisticsBackground = TRANSPARENT,
                                          .documentTabsBackground = QColor(QStringLiteral("#494850")),
                                          .toolsBackground = TRANSPARENT,
                                          .tabInactiveBackground = QColor(QStringLiteral("#615760")),
                                          .tabActiveBackground = QColor(QStringLiteral("#978897")),
                                          .tabAddBackground = QColor(QStringLiteral("#615760")),
                                          .surface = TRANSPARENT,
                                          .surfaceHover = QColor(255, 255, 255, 45),
                                          .surfaceSelected = QColor(255, 255, 255, 65),
                                          .surfacePressed = QColor(255, 255, 255, 75),
                                          .disabledSurface = TRANSPARENT,
                                          .primaryText = QColor(QStringLiteral("#D8D8F6")),
                                          .secondaryText = QColor(QStringLiteral("#B6B4C9")),
                                          .accent = QColor(QStringLiteral("#7C73FF")),
                                          .danger = QColor(QStringLiteral("#D83B45")),
                                          .dangerPressed = QColor(QStringLiteral("#B82F39")),
                                          .disabledText = QColor(QStringLiteral("#9693A5")),
                                          .shadow = TRANSPARENT,
                                          .highlightedText = QColor(Qt::white)};
    return PALETTE;
}

const UI::ThemePalette& darkPalette() {
    static const UI::ThemePalette PALETTE{.mainWidgetBackground = QColor(QStringLiteral("#202126")),
                                          .panelBackground = QColor(QStringLiteral("#292A31")),
                                          .panelBorder = QColor(QStringLiteral("#484952")),
                                          .panelSeparator = QColor(QStringLiteral("#4A4B54")),
                                          .workspaceBackground = QColor(QStringLiteral("#25262C")),
                                          .renderBackground = QColor(QStringLiteral("#25262C")),
                                          .gridLine = QColor(213, 214, 228, 40),
                                          .toolNavigationBackground = TRANSPARENT,
                                          .toolNavigationWithTabsBackground = QColor(QStringLiteral("#25262C")),
                                          .statisticsBackground = TRANSPARENT,
                                          .documentTabsBackground = TRANSPARENT,
                                          .toolsBackground = TRANSPARENT,
                                          .tabInactiveBackground = QColor(QStringLiteral("#3A3B42")),
                                          .tabActiveBackground = QColor(QStringLiteral("#25262C")),
                                          .tabAddBackground = QColor(QStringLiteral("#484952")),
                                          .surface = QColor(QStringLiteral("#292A31")),
                                          .surfaceHover = QColor(QStringLiteral("#41424B")),
                                          .surfaceSelected = QColor(QStringLiteral("#4A4B54")),
                                          .surfacePressed = QColor(QStringLiteral("#34353D")),
                                          .disabledSurface = QColor(QStringLiteral("#23242A")),
                                          .primaryText = QColor(QStringLiteral("#F1F1F4")),
                                          .secondaryText = QColor(QStringLiteral("#A4A6B0")),
                                          .accent = QColor(QStringLiteral("#7C73FF")),
                                          .danger = QColor(QStringLiteral("#D83B45")),
                                          .dangerPressed = QColor(QStringLiteral("#B82F39")),
                                          .disabledText = QColor(QStringLiteral("#777983")),
                                          .shadow = QColor(QStringLiteral("#111216")),
                                          .highlightedText = QColor(Qt::white)};
    return PALETTE;
}

const UI::ThemePalette& lightPalette() {
    static const UI::ThemePalette PALETTE{.mainWidgetBackground = QColor(QStringLiteral("#F4F4F7")),
                                          .panelBackground = QColor(QStringLiteral("#FFFFFF")),
                                          .panelBorder = QColor(QStringLiteral("#C5C6CE")),
                                          .panelSeparator = QColor(QStringLiteral("#C5C6CE")),
                                          .workspaceBackground = QColor(QStringLiteral("#FFFFFF")),
                                          .renderBackground = QColor(QStringLiteral("#FFFFFF")),
                                          .gridLine = QColor(120, 120, 120, 64),
                                          .toolNavigationBackground = TRANSPARENT,
                                          .toolNavigationWithTabsBackground = QColor(QStringLiteral("#FFFFFF")),
                                          .statisticsBackground = TRANSPARENT,
                                          .documentTabsBackground = TRANSPARENT,
                                          .toolsBackground = TRANSPARENT,
                                          .tabInactiveBackground = QColor(QStringLiteral("#D2D3D9")),
                                          .tabActiveBackground = QColor(QStringLiteral("#FFFFFF")),
                                          .tabAddBackground = QColor(QStringLiteral("#DCDDE3")),
                                          .surface = QColor(QStringLiteral("#FFFFFF")),
                                          .surfaceHover = QColor(QStringLiteral("#E5E7F0")),
                                          .surfaceSelected = QColor(QStringLiteral("#F0F1F7")),
                                          .surfacePressed = QColor(QStringLiteral("#D8DAE5")),
                                          .disabledSurface = QColor(QStringLiteral("#EBECF0")),
                                          .primaryText = QColor(QStringLiteral("#202126")),
                                          .secondaryText = QColor(QStringLiteral("#676B77")),
                                          .accent = QColor(QStringLiteral("#5147D8")),
                                          .danger = QColor(QStringLiteral("#C82F3A")),
                                          .dangerPressed = QColor(QStringLiteral("#A92530")),
                                          .disabledText = QColor(QStringLiteral("#9A9DA7")),
                                          .shadow = QColor(QStringLiteral("#D2D4DC")),
                                          .highlightedText = QColor(Qt::white)};
    return PALETTE;
}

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

const UI::ThemePalette& UI::AppTheme::palette(const ThemeVariant variant) {
    switch (variant) {
        case ThemeVariant::Main:
            return mainPalette();
        case ThemeVariant::Dark:
            return darkPalette();
        case ThemeVariant::Light:
            return lightPalette();
    }
    qFatal("Unknown theme variant");
}

const UI::ThemePalette& UI::AppTheme::currentPalette() {
    if (const auto* app = qobject_cast<QApplication*>(QCoreApplication::instance())) {
        if (const auto* style = dynamic_cast<const AppStyle*>(app->style())) {
            return *style->currentPalette_;
        }
    }
    return darkPalette();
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
