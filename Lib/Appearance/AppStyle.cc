#include "AppStyle.h"

#include "Metrics.h"
#include "../Controls/ToolButton.h"
#include "../Menus/BaseMenu.h"
#include "../Menus/BaseConstraintMenu.h"
#include "../Menus/FileMenu.h"
#include "../Menus/BaseToolsMenu.h"

#include <QAction>
#include <QPainter>
#include <QPainterPath>
#include <QPixmapCache>
#include <QStyleOptionComboBox>
#include <QStyleOptionButton>
#include <QStyleOptionSlider>
#include <QStyleOptionToolButton>
#include <QStyleOptionMenuItem>

namespace {
    namespace Metrics = UI::Metrics;

    constexpr int ICON_RECOLOR_MIN_PANEL_LIGHTNESS = 180;
    constexpr int ICON_RECOLOR_MIN_CHANNEL_VALUE = 206;

    struct MenuItemText {
        QString label;
        QString shortcut;
    };

    MenuItemText menuItemText(const QString& text) {
        const qsizetype separatorIndex = text.lastIndexOf(QLatin1Char('\t'));
        if (separatorIndex < 0) {
            return {text, QString()};
        }
        return {text.left(separatorIndex), text.mid(separatorIndex + 1)};
    }

    int menuItemTextWidth(const QStyleOptionMenuItem& item) {
        const MenuItemText text = menuItemText(item.text);
        int width = item.fontMetrics.horizontalAdvance(text.label);
        if (!text.shortcut.isEmpty()) {
            QFont shortcutFont = item.font;
            if (shortcutFont.pixelSize() > 0) {
                shortcutFont.setPixelSize(qMax(Metrics::MENU_SHORTCUT_FONT_MINIMUM_SIZE,
                                                   shortcutFont.pixelSize() - Metrics::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
            }
            width += QFontMetrics(shortcutFont).horizontalAdvance(text.shortcut) + Metrics::MENU_SHORTCUT_GAP;
        }
        return width;
    }

    void drawButtonPanel(QPainter& painter, const QRect& rect, const QColor& color,
                         const int radius = UI::Metrics::BUTTON_RADIUS, const bool inset = true) {
        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(inset ? rect.adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                               -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL) : rect, radius, radius);
        painter.restore();
    }

    QPixmap iconPixmap(const QIcon& icon, const QSize size, const qreal scale, const QIcon::Mode mode,
                       const UI::ThemePalette& colors) {
        const auto pixmap = icon.pixmap(size, scale, mode, QIcon::Off);
        if (pixmap.isNull() || colors.panelBackground.lightness() < ICON_RECOLOR_MIN_PANEL_LIGHTNESS) {
            return pixmap;
        }
        const QString key = QStringLiteral("ourpaint.icon.%1.%2.%3.%4.%5.%6")
                                .arg(icon.cacheKey()).arg(size.width()).arg(size.height())
                                .arg(scale).arg(static_cast<int>(mode)).arg(colors.primaryText.rgba());
        QPixmap result;
        if (QPixmapCache::find(key, &result)) {
            return result;
        }
        auto image = pixmap.toImage().convertToFormat(QImage::Format_ARGB32);
        const auto foreground = mode == QIcon::Disabled ? colors.disabledText : colors.primaryText;
        for (int y = 0; y < image.height(); ++y) {
            auto *row = reinterpret_cast<QRgb *>(image.scanLine(y));
            for (int x = 0; x < image.width(); ++x) {
                const auto pixel = row[x];
                if (qAlpha(pixel) && qMin(qRed(pixel), qMin(qGreen(pixel), qBlue(pixel))) >= ICON_RECOLOR_MIN_CHANNEL_VALUE) {
                    row[x] = qRgba(foreground.red(), foreground.green(), foreground.blue(), qAlpha(pixel));
                }
            }
        }
        result = QPixmap::fromImage(std::move(image));
        QPixmapCache::insert(key, result);
        return result;
    }

    void drawSymbol(QPainter& painter, const QStyleOptionToolButton& option, const QColor& color) {
        const auto mode = option.state & QStyle::State_Enabled ? QIcon::Normal : QIcon::Disabled;
        const auto scale = painter.device()->devicePixelRatioF();
        const QPixmap symbol = iconPixmap(option.icon, option.iconSize, scale, mode,
                                          UI::AppTheme::currentPalette());
        if (symbol.isNull()) {
            painter.save();
            painter.setPen(color);
            painter.drawText(option.rect, Qt::AlignCenter, option.text);
            painter.restore();
            return;
        }

        // Center the raster on device pixels to avoid resampling at fractional scale factors.
        const QRect bounds(option.rect.topLeft() * scale, option.rect.size() * scale);
        const QRect target = QStyle::alignedRect(option.direction, Qt::AlignCenter, symbol.size(), bounds);
        painter.drawPixmap(QRectF(QPointF(target.topLeft()) / scale, QSizeF(target.size()) / scale),
                           symbol, QRectF(symbol.rect()));
    }

    void drawMenuIndicator(QPainter& painter, const QRect& rect, const QColor& color) {
        const qreal centerX = rect.right() - Metrics::MENU_INDICATOR_RIGHT_INSET;
        const qreal tipY = rect.bottom() - Metrics::MENU_INDICATOR_BOTTOM_INSET;
        const qreal halfWidth = Metrics::MENU_INDICATOR_HALF_WIDTH;
        const qreal baseY = tipY - Metrics::MENU_INDICATOR_TIP_INSET;
        QPainterPath path;
        path.moveTo(centerX - halfWidth, baseY);
        path.lineTo(centerX + halfWidth, baseY);
        path.lineTo(centerX, tipY);
        path.closeSubpath();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(path);
        painter.restore();
    }
}

UI::AppStyle::AppStyle(const ThemePalette& palette) : currentPalette_(&palette) {
}

QPalette UI::AppStyle::standardPalette() const {
    return currentPalette_->toQPalette();
}

QSize UI::AppStyle::sizeFromContents(const ContentsType type, const QStyleOption *option,
                                    const QSize& contentsSize, const QWidget *widget) const {
    if (type == CT_ComboBox || type == CT_SpinBox || type == CT_LineEdit || type == CT_PushButton) {
        const auto size = QCommonStyle::sizeFromContents(type, option, contentsSize, widget);
        return size.expandedTo(QSize(Metrics::ZERO_INSET, Metrics::MENU_ITEM_MINIMUM_HEIGHT));
    }
    const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (type == CT_MenuItem && item) {
        const int menuWidthExtra = dynamic_cast<const FileMenu *>(widget)
                                       ? Metrics::MENU_FILE_TEXT_WIDTH_EXTRA
                                       : Metrics::MENU_TEXT_WIDTH_EXTRA;
        if (item->menuItemType == QStyleOptionMenuItem::Separator) {
            return QSize(contentsSize.width() + menuWidthExtra, Metrics::MENU_SEPARATOR_HEIGHT);
        }
        if (dynamic_cast<const BaseToolsMenu *>(widget) || dynamic_cast<const BaseConstraintMenu *>(widget)) {
            return QSize(menuItemTextWidth(*item) + Metrics::MENU_TEXT_WIDTH_EXTRA,
                         qMax(Metrics::MENU_TOOL_ITEM_MINIMUM_HEIGHT,
                              item->fontMetrics.height() + Metrics::MENU_TOOL_ITEM_VERTICAL_TEXT_INSET));
        }
        return QSize(menuItemTextWidth(*item) + menuWidthExtra,
                     qMax(Metrics::MENU_ITEM_MINIMUM_HEIGHT,
                          item->fontMetrics.height() + Metrics::MENU_ITEM_VERTICAL_TEXT_INSET));
    }
    return QCommonStyle::sizeFromContents(type, option, contentsSize, widget);
}

void UI::AppStyle::drawControl(const ControlElement element, const QStyleOption *option,
                               QPainter *painter, const QWidget *widget) const {
    if (element == CE_PushButtonLabel && option && painter && widget &&
        widget->property("uiSettingsCategoryButton").toBool()) {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (button) {
            painter->save();
            painter->setPen(button->state & State_Enabled ? currentPalette_->primaryText
                                                          : currentPalette_->disabledText);
            painter->drawText(button->rect.adjusted(Metrics::MENU_BUTTON_TEXT_LEFT_INSET, Metrics::ZERO_INSET,
                                                  Metrics::ZERO_INSET, Metrics::ZERO_INSET),
                              Qt::AlignVCenter | Qt::AlignLeft, button->text);
            painter->restore();
            return;
        }
    }
    if (element == CE_PushButtonLabel && option && painter && widget &&
        widget->property("uiTabNameButton").toBool()) {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (button) {
            painter->save();
            QColor textColor = button->state & State_Enabled
                                   ? currentPalette_->primaryText
                                   : currentPalette_->disabledText;
            if ((button->state & State_Enabled) && widget->property("uiTabHovered").toBool()) {
                textColor = textColor.lighter(Metrics::DOCUMENT_TAB_HOVER_TEXT_LIGHTENING);
            }
            painter->setPen(textColor);
            painter->drawText(button->rect, Qt::AlignCenter, button->text);
            painter->restore();
            return;
        }
    }
    if (element == CE_ToolButtonLabel && option && painter && widget &&
        widget->property("uiNavigationButton").toBool()) {
        const auto *toolButton = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        if (toolButton) {
            painter->save();
            painter->setPen(toolButton->state & State_Enabled ? currentPalette_->primaryText
                                                               : currentPalette_->disabledText);
            painter->setFont(toolButton->font);
            painter->drawText(toolButton->rect, Qt::AlignVCenter | Qt::AlignLeft, toolButton->text);
            painter->restore();
            return;
        }
    }
    const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (element != CE_MenuItem || !item || !painter) {
        QCommonStyle::drawControl(element, option, painter, widget);
        return;
    }
    const auto& colors = *currentPalette_;
    const bool isFileMenu = dynamic_cast<const FileMenu *>(widget) != nullptr;
    painter->save();
    if (item->menuItemType == QStyleOptionMenuItem::Separator) {
        painter->setPen(colors.panelSeparator);
        const int y = item->rect.center().y();
        painter->drawLine(item->rect.left() + Metrics::MENU_SEPARATOR_HORIZONTAL_INSET, y,
                          item->rect.right() - Metrics::MENU_SEPARATOR_HORIZONTAL_INSET, y);
        painter->restore();
        return;
    }
    if (item->state & State_Selected) {
        drawButtonPanel(*painter, item->rect.adjusted(Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                 Metrics::MENU_HOVER_VERTICAL_INSET,
                                                 -Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                 -Metrics::MENU_HOVER_VERTICAL_INSET), colors.surfaceHover);
    }
    const int menuIconSize = isFileMenu ? Metrics::MENU_FILE_ICON_SIZE : Metrics::MENU_ICON_SIZE;
    const int menuIconVerticalInset = isFileMenu
                                          ? Metrics::MENU_FILE_ICON_SIZE / Metrics::TWO_PIXELS
                                          : Metrics::MENU_ICON_VERTICAL_INSET;
    const QRect iconRect(item->rect.left() + Metrics::MENU_ICON_LEFT_INSET,
                         item->rect.center().y() - menuIconVerticalInset,
                         menuIconSize, menuIconSize);
    if (!item->icon.isNull()) {
        const auto pixmap = iconPixmap(item->icon, iconRect.size(), painter->device()->devicePixelRatioF(),
                                       QIcon::Normal, colors);
        painter->drawPixmap(iconRect, pixmap);
    }
    const MenuItemText text = menuItemText(item->text);
    const int textLeftInset = isFileMenu ? Metrics::MENU_FILE_TEXT_LEFT_INSET
                                         : Metrics::MENU_TEXT_LEFT_INSET;
    const QRect textRect = item->rect.adjusted(textLeftInset, Metrics::ZERO_INSET,
                                                  -Metrics::MENU_TEXT_RIGHT_INSET, Metrics::ZERO_INSET);
    const QColor textColor = item->state & State_Enabled ? colors.primaryText : colors.disabledText;
    painter->setPen(textColor);
    if (text.shortcut.isEmpty()) {
        painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
    } else {
        QFont shortcutFont = item->font;
        if (shortcutFont.pixelSize() > 0) {
            shortcutFont.setPixelSize(qMax(Metrics::MENU_SHORTCUT_FONT_MINIMUM_SIZE,
                                                   shortcutFont.pixelSize() - Metrics::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
        }
        const QFontMetrics shortcutMetrics(shortcutFont);
        const int shortcutWidth = shortcutMetrics.horizontalAdvance(text.shortcut);
        const QRect shortcutRect(textRect.right() - shortcutWidth + Metrics::ONE_PIXEL, textRect.top(),
                                 shortcutWidth, textRect.height());
        const QRect labelRect = textRect.adjusted(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                                    -shortcutWidth - Metrics::MENU_SHORTCUT_GAP,
                                                    Metrics::ZERO_INSET);
        painter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
        painter->setFont(shortcutFont);
        QColor shortcutColor = item->state & State_Enabled ? colors.secondaryText : colors.disabledText;
        shortcutColor.setAlphaF(shortcutColor.alphaF() * Metrics::MENU_SHORTCUT_OPACITY_MULTIPLIER);
        painter->setPen(shortcutColor);
        painter->drawText(shortcutRect, Qt::AlignVCenter | Qt::AlignRight, text.shortcut);
    }
    painter->restore();
}

int UI::AppStyle::pixelMetric(const PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    switch (metric) {
    case PM_SliderThickness:
    case PM_SliderLength:
        return Metrics::SETTINGS_SLIDER_HANDLE_LENGTH;
    case PM_IndicatorHeight:
    case PM_IndicatorWidth:
        return Metrics::MENU_INDICATOR_HEIGHT;
    case PM_CheckBoxLabelSpacing:
        return Metrics::CHECKBOX_LABEL_SPACING;
    case PM_ButtonMargin:
    case PM_LayoutHorizontalSpacing:
    case PM_LayoutVerticalSpacing:
        return Metrics::ITEM_SPACING;
    case PM_DefaultFrameWidth:
        return Metrics::ONE_PIXEL;
    case PM_MenuPanelWidth:
        if (dynamic_cast<const BaseMenu *>(widget)) {
            return Metrics::ZERO_INSET;
        }
        break;
    default:
        break;
    }
    return QCommonStyle::pixelMetric(metric, option, widget);
}

int UI::AppStyle::styleHint(const StyleHint hint, const QStyleOption *option,
                           const QWidget *widget, QStyleHintReturn *returnData) const {
    if (hint == SH_Menu_MouseTracking && dynamic_cast<const BaseMenu *>(widget)) {
        return true;
    }
    return QCommonStyle::styleHint(hint, option, widget, returnData);
}

void UI::AppStyle::drawPrimitive(const PrimitiveElement element, const QStyleOption *option,
                                QPainter *painter, const QWidget *widget) const {
    if (!option || !painter) {
        return;
    }
    const auto& colors = *currentPalette_;
    if (widget && widget->property("uiSettingsSeparator").toBool() && element == PE_Frame) {
        painter->save();
        painter->setPen(colors.panelSeparator);
        painter->drawLine(option->rect.center().x(), option->rect.top(),
                          option->rect.center().x(), option->rect.bottom());
        painter->restore();
        return;
    }
    if (widget && widget->property("uiSettingsCategoryButton").toBool() &&
        element == PE_PanelButtonCommand) {
        if (option->state & State_On) {
            drawButtonPanel(*painter, option->rect, colors.surfaceSelected, Metrics::BUTTON_RADIUS, false);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(option->state & State_Enabled ? colors.accent : colors.disabledSurface);
            painter->drawRoundedRect(QRectF(option->rect.left(), option->rect.top() + Metrics::SETTINGS_CATEGORY_INDICATOR_TOP_INSET,
                                            Metrics::SETTINGS_CATEGORY_INDICATOR_WIDTH,
                                            qMax(Metrics::ZERO_INSET, option->rect.height() -
                                                 Metrics::SETTINGS_CATEGORY_INDICATOR_BOTTOM_INSET)),
                                  Metrics::SETTINGS_CATEGORY_INDICATOR_RADIUS,
                                  Metrics::SETTINGS_CATEGORY_INDICATOR_RADIUS);
            painter->restore();
        } else if (option->state & State_MouseOver) {
            drawButtonPanel(*painter, option->rect, colors.surfaceHover, Metrics::BUTTON_RADIUS, false);
        }
        return;
    }
    if (widget && widget->property("uiSettingsInput").toBool() &&
        (element == PE_Frame || element == PE_FrameLineEdit || element == PE_PanelLineEdit)) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const QColor borderColor = option->state & State_HasFocus ? colors.accent : colors.panelBorder;
        painter->setPen(QPen(borderColor, Metrics::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               -Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               -Metrics::SETTINGS_BORDER_HALF_PIXEL),
                                         Metrics::SETTINGS_INPUT_RADIUS,
                                         Metrics::SETTINGS_INPUT_RADIUS);
        painter->restore();
        return;
    }
    if (widget && widget->property("uiSettingsCheckBox").toBool() &&
        element == PE_IndicatorCheckBox) {
        const QRectF indicator(QRectF(option->rect).center().x() - Metrics::SETTINGS_INDICATOR_HALF_SIZE,
                               QRectF(option->rect).center().y() - Metrics::SETTINGS_INDICATOR_HALF_SIZE,
                               Metrics::SETTINGS_INDICATOR_SIZE, Metrics::SETTINGS_INDICATOR_SIZE);
        const bool enabled = option->state & State_Enabled;
        const bool checked = option->state & State_On;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(enabled ? (checked ? colors.accent : colors.panelBorder)
                                     : colors.disabledText, Metrics::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(checked ? colors.accent : colors.panelBackground);
        painter->drawRoundedRect(indicator, Metrics::SETTINGS_INDICATOR_RADIUS,
                                 Metrics::SETTINGS_INDICATOR_RADIUS);
        if (checked) {
            QPainterPath checkMark;
            checkMark.moveTo(indicator.left() + Metrics::SETTINGS_CHECK_MARK_FIRST_POINT_OFFSET,
                             indicator.center().y());
            checkMark.lineTo(indicator.left() + Metrics::SETTINGS_CHECK_MARK_SECOND_POINT_OFFSET,
                             indicator.bottom() - Metrics::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            checkMark.lineTo(indicator.right() - Metrics::SETTINGS_CHECK_MARK_HORIZONTAL_END_INSET,
                             indicator.top() + Metrics::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            painter->setPen(QPen(enabled ? colors.highlightedText : colors.disabledText,
                                 Metrics::SETTINGS_CHECK_MARK_STROKE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(checkMark);
        }
        painter->restore();
        return;
    }
    if (widget && widget->property("uiTransparentControlFrame").toBool() &&
        (element == PE_PanelLineEdit || element == PE_FrameLineEdit || element == PE_Frame ||
         element == PE_FrameFocusRect || element == PE_FrameButtonBevel)) {
        return;
    }
    if (element == PE_PanelMenu) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(colors.panelBorder);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect), Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
        painter->restore();
        return;
    }
    if (element == PE_PanelButtonCommand && widget && widget->property("uiTabNameButton").toBool()) {
        return;
    }
    if (element == PE_PanelButtonCommand && widget && widget->property("uiTransparentButton").toBool()) {
        return;
    }
    if (element == PE_PanelTipLabel) {
        painter->save();
        painter->setPen(colors.surfaceHover);
        painter->setBrush(colors.mainWidgetBackground);
        painter->drawRect(option->rect.adjusted(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                                   -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL));
        painter->restore();
        return;
    }
    if (element == PE_PanelButtonCommand || element == PE_PanelButtonTool) {
        const auto state = option->state;
        const QColor *background = &colors.surface;
        if (!(state & State_Enabled)) {
            background = &colors.disabledSurface;
        } else if (state & State_Sunken) {
            background = &colors.surfacePressed;
        } else if (state & State_On) {
            background = &colors.surfaceSelected;
        } else if (state & (State_MouseOver | State_HasFocus)) {
            background = widget && widget->property("uiStrongHighlight").toBool()
                             ? &colors.surfaceSelected
                             : &colors.surfaceHover;
        } else if (state & State_AutoRaise) {
            return;
        }
        const bool squareButton = widget && widget->property("uiSquareButton").toBool();
        const bool compactTopBarHighlight = widget &&
            widget->property("uiActionStyle").toString() == QStringLiteral("compactTopBar");
        const QRect panelRect = compactTopBarHighlight
                                    ? option->rect.adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                                                   -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL)
                                    : option->rect;
        drawButtonPanel(*painter, panelRect, *background,
                        squareButton ? Metrics::ZERO_RADIUS : Metrics::BUTTON_RADIUS);
        return;
    }
    QCommonStyle::drawPrimitive(element, option, painter, widget);
}

QRect UI::AppStyle::subControlRect(const ComplexControl control, const QStyleOptionComplex *option,
                                   const SubControl part, const QWidget *widget) const {
    if (control == CC_Slider && widget && widget->property("uiSettingsSlider").toBool()) {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (slider && slider->orientation == Qt::Horizontal) {
            const QRect bounds = slider->rect;
            const int center = bounds.center().y();
            if (part == SC_SliderGroove) {
                return {bounds.left(), center - Metrics::SETTINGS_SLIDER_GROOVE_TOP_INSET,
                        bounds.width(), Metrics::SETTINGS_SLIDER_GROOVE_HEIGHT};
            }
            if (part == SC_SliderHandle) {
                const int length = qMin(bounds.width(), pixelMetric(PM_SliderLength, option, widget));
                const int offset = sliderPositionFromValue(slider->minimum, slider->maximum,
                                                          slider->sliderPosition, bounds.width() - length,
                                                          slider->upsideDown);
                return {bounds.left() + offset, center - Metrics::SETTINGS_SLIDER_HANDLE_CENTER_OFFSET, length,
                        Metrics::SETTINGS_SLIDER_HANDLE_HEIGHT};
            }
        }
    }
    const QRect rect = QCommonStyle::subControlRect(control, option, part, widget);
    if ((control == CC_SpinBox && part == SC_SpinBoxEditField)
        || (control == CC_ComboBox && part == SC_ComboBoxEditField)) {
        return rect.adjusted(Metrics::SETTINGS_INPUT_LEFT_INSET, Metrics::SETTINGS_INPUT_TOP_INSET,
                               -Metrics::SETTINGS_INPUT_RIGHT_INSET,
                               -Metrics::SETTINGS_INPUT_BOTTOM_INSET);
    }
    return rect;
}

void UI::AppStyle::drawComplexControl(const ComplexControl control, const QStyleOptionComplex *option,
                                     QPainter *painter, const QWidget *widget) const {
    if (!option || !painter) {
        return;
    }
    const auto& colors = *currentPalette_;
    if (control == CC_ComboBox || control == CC_SpinBox) {
        const bool enabled = option->state & State_Enabled;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const bool focused = option->state & (State_HasFocus | State_MouseOver);
        painter->setPen(QPen(focused ? colors.accent : colors.panelBorder,
                         Metrics::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               -Metrics::SETTINGS_BORDER_HALF_PIXEL,
                                                               -Metrics::SETTINGS_BORDER_HALF_PIXEL),
                                         Metrics::SETTINGS_BUTTON_RADIUS,
                                         Metrics::SETTINGS_BUTTON_RADIUS);
        painter->setPen(QPen(enabled ? colors.primaryText : colors.disabledText,
                             Metrics::COMBO_BORDER_STROKE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        const auto arrow = [painter](const QPointF center, const qreal direction) {
            QPainterPath path;
            path.moveTo(center + QPointF(-Metrics::COMBO_ARROW_HALF_WIDTH,
                                                     -Metrics::COMBO_ARROW_HALF_HEIGHT * direction));
            path.lineTo(center + QPointF(Metrics::ZERO_INSET,
                                                     Metrics::COMBO_ARROW_HALF_HEIGHT * direction));
            path.lineTo(center + QPointF(Metrics::COMBO_ARROW_HALF_WIDTH,
                                                     -Metrics::COMBO_ARROW_HALF_HEIGHT * direction));
            painter->drawPath(path);
        };
        if (control == CC_ComboBox) {
            const auto rect = subControlRect(control, option, SC_ComboBoxArrow, widget);
            arrow(rect.center(), 1);
        } else {
            if (option->subControls & SC_SpinBoxUp) {
                arrow(subControlRect(control, option, SC_SpinBoxUp, widget).center(), -1);
            }
            if (option->subControls & SC_SpinBoxDown) {
                arrow(subControlRect(control, option, SC_SpinBoxDown, widget).center(), 1);
            }
        }
        painter->restore();
        return;
    }
    if (control == CC_Slider && widget && widget->property("uiSettingsSlider").toBool()) {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (slider && slider->orientation == Qt::Horizontal) {
            const QRect groove = subControlRect(CC_Slider, option, SC_SliderGroove, widget);
            const QRect handle = subControlRect(CC_Slider, option, SC_SliderHandle, widget);
            const int trackHeight = Metrics::SETTINGS_SLIDER_TRACK_HEIGHT;
            const QRect track(groove.left(), groove.center().y() - trackHeight / 2,
                              groove.width(), trackHeight);
            const int activeRight = qBound(track.left(), handle.center().x(), track.right());
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(colors.panelBorder);
            const qreal trackRadius = trackHeight * Metrics::SETTINGS_SLIDER_TRACK_RADIUS_RATIO;
            painter->drawRoundedRect(track, trackRadius, trackRadius);
            painter->setBrush(option->state & State_Enabled ? colors.accent : colors.disabledSurface);
            painter->drawRoundedRect(QRect(track.left(), track.top(),
                                           qMax(trackHeight, activeRight - track.left()), track.height()),
                                     trackRadius, trackRadius);
            painter->setBrush(option->state & State_Enabled ? colors.primaryText : colors.disabledText);
            painter->drawEllipse(handle.center(), Metrics::SETTINGS_SLIDER_DOT_RADIUS,
                                 Metrics::SETTINGS_SLIDER_DOT_RADIUS);
            painter->restore();
            return;
        }
    }
    const auto *button = qobject_cast<const ToolButton *>(widget);
    const auto *tool = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (control != CC_ToolButton || !tool) {
        QCommonStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    const bool enabled = tool->state & State_Enabled;
    const bool pressed = tool->state & (State_Sunken | State_On);
    if (widget && widget->property("uiWelcomeAction").toBool()) {
        const auto *command = qobject_cast<const QToolButton *>(widget);
        const auto *action = command ? command->defaultAction() : nullptr;
        const bool primary = widget->property("uiPrimary").toBool();
        QColor background = primary ? colors.accent.darker(Metrics::WELCOME_ACTION_PRIMARY_DARKENING) : colors.panelBackground;
        if (pressed) {
            background = background.darker(Metrics::WELCOME_ACTION_PRESSED_DARKENING);
        } else if (tool->state & (State_MouseOver | State_HasFocus)) {
            background = primary ? background.lighter(Metrics::WELCOME_ACTION_PRIMARY_HOVER_LIGHTENING) : colors.tabInactiveBackground;
        }
        drawButtonPanel(*painter, tool->rect, background, Metrics::WELCOME_ACTION_RADIUS, false);
        painter->save();
        const QRect bounds = tool->rect.adjusted(Metrics::WELCOME_ACTION_HORIZONTAL_INSET, Metrics::ZERO_INSET,
                                                     -Metrics::WELCOME_ACTION_HORIZONTAL_INSET,
                                                     Metrics::ZERO_INSET);
        const auto textColor = primary ? colors.highlightedText : colors.primaryText;
        painter->setPen(textColor);
        painter->drawText(bounds, Qt::AlignLeft | Qt::AlignVCenter, tool->text);
        if (action) {
            const auto shortcut = action->shortcut().toString(QKeySequence::NativeText);
            const auto small = AppTheme::font(TypographyRole::ToolTip);
            if (bounds.width() > tool->fontMetrics.horizontalAdvance(tool->text) +
                                     QFontMetrics(small).horizontalAdvance(shortcut) + Metrics::WELCOME_ACTION_SHORTCUT_GAP) {
                painter->setFont(small);
                painter->setPen(primary ? textColor : colors.secondaryText);
                painter->drawText(bounds, Qt::AlignRight | Qt::AlignVCenter, shortcut);
            }
        }
        painter->restore();
        return;
    }
    const bool danger = enabled && button && button->buttonName() == ButtonName::CloseWindow &&
                        (pressed || tool->state & State_MouseOver);
    const bool createTabButton = button && button->buttonName() == ButtonName::NewDocumentTab;

    if (createTabButton) {
        const QColor& background = pressed ? colors.surfacePressed
                                           : tool->state & State_MouseOver ? colors.surfaceSelected
                                                                           : colors.tabAddBackground;
        drawButtonPanel(*painter, tool->rect, background, Metrics::ZERO_RADIUS, false);
    } else if (danger) {
        const int radius = button && button->property("uiSquareButton").toBool()
                               ? Metrics::ZERO_RADIUS
                               : Metrics::BUTTON_RADIUS;
        drawButtonPanel(*painter, tool->rect, pressed ? colors.dangerPressed : colors.danger, radius);
    } else {
        drawPrimitive(PE_PanelButtonTool, tool, painter, widget);
    }
    const QColor& foreground = enabled ? colors.primaryText : colors.disabledText;
    drawSymbol(*painter, *tool, danger ? colors.highlightedText : foreground);
    if (widget && widget->property("uiMenuIndicator").toBool()) {
        drawMenuIndicator(*painter, tool->rect, foreground);
    }
}
