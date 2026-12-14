#ifndef OURPAINT_UI_APPTHEME_H
#define OURPAINT_UI_APPTHEME_H

#include <QColor>
#include <QFont>
#include <QPalette>

class QApplication;

namespace UI {
    enum class ThemeVariant {
        Main,
        Dark,
        Light
    };

    enum class TypographyRole {
        Body,
        NavigationLabel,
        SectionTitle,
        DisplayTitle,
        ToolTip
    };

    enum class ThemeColorRole {
        PanelBackground,
        PainterBackground,
        ToolNavigationBackground,
        StatisticsBackground,
        DocumentTabsBackground,
        ToolsBackground
    };

    struct ThemePalette {
        QColor mainWidgetBackground;
        QColor panelBackground;
        QColor panelBorder;
        QColor panelSeparator;
        QColor workspaceBackground;
        QColor painterBackground;
        QColor gridLine;
        QColor toolNavigationBackground;
        QColor toolNavigationWithTabsBackground;
        QColor statisticsBackground;
        QColor documentTabsBackground;
        QColor toolsBackground;
        QColor tabInactiveBackground;
        QColor tabActiveBackground;
        QColor tabAddBackground;
        QColor surface;
        QColor surfaceHover;
        QColor surfaceSelected;
        QColor surfacePressed;
        QColor disabledSurface;
        QColor primaryText;
        QColor secondaryText;
        QColor accent;
        QColor danger;
        QColor dangerPressed;
        QColor disabledText;
        QColor shadow;
        QColor highlightedText;

        QColor color(ThemeColorRole role) const;
        QPalette toQPalette() const;
    };

    class AppTheme final {
    public:
        static void applyTo(QApplication& application, ThemeVariant variant = ThemeVariant::Main);
        static const ThemePalette& palette(ThemeVariant variant);
        static const ThemePalette& currentPalette();
        static QFont font(TypographyRole typographyRole);
    };
}

#endif // OURPAINT_UI_APPTHEME_H
