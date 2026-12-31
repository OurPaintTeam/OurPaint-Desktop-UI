#ifndef OURPAINT_UI_APPSTYLE_H
#define OURPAINT_UI_APPSTYLE_H

#include <QCommonStyle>

#include "AppTheme.h"
#include "IconPixmapCache.h"

class QStyleOptionMenuItem;
class QStyleOptionToolButton;

namespace UI {
class AppStyle final : public QCommonStyle {
public:
    void paintIcon(QPainter &painter, const QRect &rect, const QIcon &icon, bool enabled, QIcon::State state = QIcon::Off) const;
    QPalette standardPalette() const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget = nullptr) const override;

    int pixelMetric(PixelMetric metric, const QStyleOption *option = nullptr, const QWidget *widget = nullptr) const override;
    int styleHint(StyleHint hint, const QStyleOption *option = nullptr, const QWidget *widget = nullptr, QStyleHintReturn *returnData = nullptr) const override;
    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget = nullptr) const override;

    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget = nullptr) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget = nullptr) const override;

private:
    friend class AppTheme;

    explicit AppStyle(const ThemePalette &palette);

    bool drawButtonLabel(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawNavigationLabel(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    void drawMenuItem(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget) const;
    void drawMenuIcon(const QStyleOptionMenuItem *item, QPainter *painter, const QRect &menuItemRect, const QString &label, bool isFileMenu) const;
    void drawMenuContent(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget, const QRect &menuItemRect) const;
    QRect menuTextRect(const QStyleOptionMenuItem *item, const QWidget *widget, const QRect &menuItemRect) const;
    bool drawEditorFrame(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawPanelButton(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawSettingsField(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawComboPopup(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    void drawSubmenuIndicator(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget, const QRect &menuItemRect,
                              const QRect &textRect) const;
    bool drawSettingsCheckBox(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawAssociationCheckBox(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawMenuPanel(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    void drawButtonBackground(const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    bool drawButtonSurface(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const;
    void drawScrollBar(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const;
    void drawInputArrows(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const;
    void drawToolButton(const QStyleOptionToolButton *tool, QPainter *painter, const QWidget *widget) const;

    mutable Detail::IconPixmapCache icons_;
    const ThemePalette *currentPalette_;
};
}  // namespace UI

#endif  // OURPAINT_UI_APPSTYLE_H
