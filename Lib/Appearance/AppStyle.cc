#include "AppStyle.h"

#include "Metrics.h"
#include "../Controls/ToolButton.h"
#include "../Menus/BaseMenu.h"
#include "../Menus/BaseConstraintMenu.h"
#include "../Menus/FileMenu.h"
#include "../Menus/BaseToolsMenu.h"
#include "../Menus/ExportMenu.h"
#include "../Menus/RecentFilesMenu.h"
#include "../Localization/LocalizationTypes.h"
#include "../Localization/TranslationManager.h"

#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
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
    const QColor DOCUMENT_SCROLLBAR_THUMB_COLOR(QStringLiteral("#D8D8F6"));

    const QIcon& submenuIndicatorIcon() {
        static const QIcon icon(QStringLiteral(":/OurPaint/Icons/Controls/Overflow.svg"));
        return icon;
    }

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

    MenuItemText menuActionText(const QAction& action) {
        MenuItemText text = menuItemText(action.text());
        if (text.shortcut.isEmpty() && !action.shortcut().isEmpty()) {
            text.shortcut = action.shortcut().toString(QKeySequence::NativeText);
        }
        return text;
    }

    int menuShortcutGap(const QWidget *widget) {
        return dynamic_cast<const UI::FileMenu *>(widget)
                   ? Metrics::MENU_FILE_SHORTCUT_GAP
                   : Metrics::MENU_SHORTCUT_GAP;
    }

    QFont menuShortcutFont(const QFont& font) {
        QFont shortcutFont = font;
        if (shortcutFont.pixelSize() > 0) {
            shortcutFont.setPixelSize(qMax(Metrics::MENU_SHORTCUT_FONT_MINIMUM_SIZE,
                                           shortcutFont.pixelSize() - Metrics::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
        }
        return shortcutFont;
    }

    struct MenuTextColumns {
        int labelWidth{Metrics::ZERO_SIZE};
        int shortcutWidth{Metrics::ZERO_SIZE};
    };

    MenuTextColumns fileMenuTextColumns(const UI::FileMenu& menu, const QFont& font) {
        MenuTextColumns columns;
        const QFontMetrics labelMetrics(font);
        const QFontMetrics shortcutMetrics(menuShortcutFont(font));
        for (const QAction *action : menu.actions()) {
            if (!action || action->isSeparator()) {
                continue;
            }
            const MenuItemText text = menuActionText(*action);
            columns.labelWidth = qMax(columns.labelWidth, labelMetrics.horizontalAdvance(text.label));
            columns.shortcutWidth = qMax(columns.shortcutWidth,
                                         shortcutMetrics.horizontalAdvance(text.shortcut));
        }
        return columns;
    }

    int menuActionsTextWidth(const QMenu& menu, const QFont& font, const int shortcutGap) {
        int width = Metrics::ZERO_SIZE;
        const QFontMetrics labelMetrics(font);
        const QFontMetrics shortcutMetrics(menuShortcutFont(font));
        for (const QAction *action : menu.actions()) {
            if (!action || action->isSeparator()) {
                continue;
            }
            const MenuItemText text = menuActionText(*action);
            int actionWidth = labelMetrics.horizontalAdvance(text.label);
            if (!text.shortcut.isEmpty()) {
                actionWidth += shortcutMetrics.horizontalAdvance(text.shortcut) + shortcutGap;
            }
            width = qMax(width, actionWidth);
        }
        return width;
    }

    int fileMenuItemWidth(const UI::FileMenu& menu, const QFont& font) {
        return menu.itemContentWidth(font);
    }

    int exportMenuItemWidth(const UI::ExportMenu& menu, const QFont& font) {
        return Metrics::MENU_EXPORT_TEXT_LEFT_INSET +
               menuActionsTextWidth(menu, font, Metrics::MENU_SHORTCUT_GAP) +
               Metrics::MENU_EXPORT_TEXT_RIGHT_INSET;
    }

    int recentFilesMenuItemWidth(const UI::RecentFilesMenu& menu, const QFont& font) {
        return menu.itemContentWidth(font);
    }

    int menuItemTextWidth(const QStyleOptionMenuItem& item, const int shortcutGap) {
        const MenuItemText text = menuItemText(item.text);
        int width = item.fontMetrics.horizontalAdvance(text.label);
        if (!text.shortcut.isEmpty()) {
            width += QFontMetrics(menuShortcutFont(item.font)).horizontalAdvance(text.shortcut) + shortcutGap;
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

    void drawTopRoundedButtonPanel(QPainter& painter, const QRect& rect, const QColor& color,
                                   const int radius) {
        const QRectF panelRect(rect);
        const qreal cornerRadius = qMin(static_cast<qreal>(radius),
                                        qMin(panelRect.width() / 2.0, panelRect.height()));
        QPainterPath path;
        path.moveTo(panelRect.left(), panelRect.bottom());
        path.lineTo(panelRect.left(), panelRect.top() + cornerRadius);
        path.quadTo(panelRect.topLeft(),
                    QPointF(panelRect.left() + cornerRadius, panelRect.top()));
        path.lineTo(panelRect.right() - cornerRadius, panelRect.top());
        path.quadTo(panelRect.topRight(),
                    QPointF(panelRect.right(), panelRect.top() + cornerRadius));
        path.lineTo(panelRect.right(), panelRect.bottom());
        path.closeSubpath();

        painter.save();
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawPath(path);
        painter.restore();
    }

    bool isFramelessPanelActionButton(const QWidget *widget) {
        if (!qobject_cast<const QPushButton *>(widget) ||
            widget->property("uiSettingsCategoryButton").toBool()) {
            return false;
        }
        for (const QWidget *ancestor = widget; ancestor; ancestor = ancestor->parentWidget()) {
            if (ancestor->property("uiFramelessPanel").toBool()) {
                return true;
            }
        }
        return false;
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
        const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
        const bool isFileMenu = fileMenu != nullptr;
        const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget);
        const bool isExportMenu = exportMenu != nullptr;
        const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget);
        const bool isRecentFilesMenu = recentFilesMenu != nullptr;
        const bool isTabContextMenu = widget && widget->property("uiTabContextMenu").toBool();
        const int menuWidthExtra = isFileMenu
                                       ? Metrics::MENU_FILE_TEXT_WIDTH_EXTRA
                                       : ((isExportMenu || isRecentFilesMenu) ? Metrics::MENU_EXPORT_TEXT_WIDTH_EXTRA
                                                       : (isTabContextMenu
                                                              ? Metrics::TAB_CONTEXT_MENU_TEXT_WIDTH_EXTRA
                                                              : Metrics::MENU_TEXT_WIDTH_EXTRA));
        const int shortcutGap = menuShortcutGap(widget);
        const MenuTextColumns fileMenuColumns = fileMenu
                                                    ? fileMenuTextColumns(*fileMenu, item->font)
                                                    : MenuTextColumns{};
        const int fileMenuTextWidth = fileMenuColumns.labelWidth + shortcutGap +
                                      fileMenuColumns.shortcutWidth;
        const int itemSubmenuIndicatorSpace = item->menuItemType == QStyleOptionMenuItem::SubMenu
                                                  ? Metrics::MENU_SUBMENU_INDICATOR_SPACE
                                                  : Metrics::ZERO_SIZE;
        if (item->menuItemType == QStyleOptionMenuItem::Separator) {
            const auto *menu = dynamic_cast<const QMenu *>(widget);
            const bool isToolMenu = dynamic_cast<const BaseToolsMenu *>(widget) ||
                                    dynamic_cast<const BaseConstraintMenu *>(widget);
            const int contentWidth = fileMenu
                                         ? fileMenuTextWidth
                                         : ((isExportMenu || isRecentFilesMenu || isToolMenu) && menu
                                                ? menuActionsTextWidth(*menu, item->font, shortcutGap)
                                                : contentsSize.width());
            const int separatorWidth = contentWidth + menuWidthExtra;
            return QSize(separatorWidth, Metrics::MENU_SEPARATOR_HEIGHT);
        }
        if (dynamic_cast<const BaseToolsMenu *>(widget) || dynamic_cast<const BaseConstraintMenu *>(widget)) {
            return QSize(menuItemTextWidth(*item, shortcutGap) + Metrics::MENU_TEXT_WIDTH_EXTRA,
                         qMax(Metrics::MENU_TOOL_ITEM_MINIMUM_HEIGHT,
                              item->fontMetrics.height() + Metrics::MENU_TOOL_ITEM_VERTICAL_TEXT_INSET));
        }
        const int textWidth = fileMenu
                                  ? fileMenuTextWidth
                                  : (isExportMenu && exportMenu
                                         ? menuActionsTextWidth(*exportMenu, item->font, shortcutGap)
                                         : (isRecentFilesMenu && recentFilesMenu
                                                ? menuActionsTextWidth(*recentFilesMenu, item->font, shortcutGap)
                                                : menuItemTextWidth(*item, shortcutGap) + itemSubmenuIndicatorSpace));
        return QSize(textWidth + menuWidthExtra,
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
            const bool enabled = toolButton->state & State_Enabled;
            const QColor textColor = enabled ? currentPalette_->primaryText
                                             : currentPalette_->disabledText;
            const bool hasIcon = !toolButton->icon.isNull();
            const int iconSize = hasIcon ? toolButton->iconSize.width() : Metrics::ZERO_SPACING;
            const int iconTextGap = !hasIcon || toolButton->text.isEmpty()
                                        ? Metrics::ZERO_SPACING
                                        : Metrics::TOOL_NAVIGATION_BUTTON_ICON_GAP;
            const int contentWidth = iconSize + iconTextGap +
                                     toolButton->fontMetrics.horizontalAdvance(toolButton->text);
            const int availableWidth = toolButton->rect.width() -
                                       Metrics::TWO_PIXELS *
                                           Metrics::TOOL_NAVIGATION_BUTTON_HORIZONTAL_INSET;
            const int left = toolButton->rect.left() + Metrics::TOOL_NAVIGATION_BUTTON_HORIZONTAL_INSET +
                             (availableWidth - contentWidth) / 2;
            const QRect iconRect(left, toolButton->rect.center().y() - iconSize / 2,
                                 iconSize, iconSize);
            if (!toolButton->icon.isNull()) {
                toolButton->icon.paint(painter, iconRect, Qt::AlignCenter,
                                       enabled ? QIcon::Normal : QIcon::Disabled,
                                       toolButton->state & State_On ? QIcon::On : QIcon::Off);
            }
            painter->setPen(textColor);
            painter->setFont(toolButton->font);
            const QRect textRect(left + iconSize + iconTextGap, toolButton->rect.top(),
                                 toolButton->rect.right() - left - iconSize - iconTextGap + 1,
                                 toolButton->rect.height());
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, toolButton->text);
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
    const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
    const bool isFileMenu = fileMenu != nullptr;
    const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget);
    const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget);
    const bool isTabContextMenu = widget && widget->property("uiTabContextMenu").toBool();
    const bool centerMenuItemText = widget && widget->property("uiMenuItemTextCentered").toBool();
    QRect menuItemRect = item->rect;
    if (fileMenu) {
        menuItemRect.setWidth(qMin(menuItemRect.width(), fileMenuItemWidth(*fileMenu, item->font)));
    } else if (exportMenu) {
        menuItemRect.setWidth(qMin(menuItemRect.width(), exportMenuItemWidth(*exportMenu, item->font)));
    } else if (recentFilesMenu) {
        menuItemRect.setWidth(qMin(menuItemRect.width(), recentFilesMenuItemWidth(*recentFilesMenu, item->font)));
    }
    painter->save();
    if (item->menuItemType == QStyleOptionMenuItem::Separator) {
        painter->setPen(colors.panelSeparator);
        const int y = menuItemRect.center().y();
        painter->drawLine(menuItemRect.left() + Metrics::MENU_SEPARATOR_HORIZONTAL_INSET, y,
                          menuItemRect.right() - Metrics::MENU_SEPARATOR_HORIZONTAL_INSET, y);
        painter->restore();
        return;
    }
    if (item->state & State_Selected) {
        drawButtonPanel(*painter, menuItemRect.adjusted(Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                 Metrics::MENU_HOVER_VERTICAL_INSET,
                                                 -Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                 -Metrics::MENU_HOVER_VERTICAL_INSET), colors.surfaceHover);
    }
    const MenuItemText text = menuItemText(item->text);
    const bool isRecentFilesAction = isFileMenu &&
        text.label == TranslationManager::translatedText(TextId::FileRecentFiles);
    const int menuIconSize = isRecentFilesAction ? Metrics::MENU_RECENT_FILES_ICON_SIZE
                                                  : (isFileMenu ? Metrics::MENU_FILE_ICON_SIZE
                                                                : Metrics::MENU_ICON_SIZE);
    const int menuIconVerticalInset = isFileMenu
                                          ? menuIconSize / Metrics::TWO_PIXELS
                                          : Metrics::MENU_ICON_VERTICAL_INSET;
    const QRect iconRect(menuItemRect.left() + Metrics::MENU_ICON_LEFT_INSET,
                         menuItemRect.center().y() - menuIconVerticalInset,
                         menuIconSize, menuIconSize);
    if (!item->icon.isNull()) {
        const auto pixmap = iconPixmap(item->icon, iconRect.size(), painter->device()->devicePixelRatioF(),
                                       QIcon::Normal, colors);
        painter->drawPixmap(iconRect, pixmap);
    }
    const int textLeftInset = isFileMenu ? Metrics::MENU_FILE_TEXT_LEFT_INSET
                                         : ((exportMenu || recentFilesMenu) ? Metrics::MENU_EXPORT_TEXT_LEFT_INSET
                                                       : (isTabContextMenu
                                                              ? Metrics::TAB_CONTEXT_MENU_TEXT_LEFT_INSET
                                                              : Metrics::MENU_TEXT_LEFT_INSET));
    const int textRightInset = isFileMenu ? Metrics::MENU_FILE_TEXT_RIGHT_INSET
                                          : ((exportMenu || recentFilesMenu) ? Metrics::MENU_EXPORT_TEXT_RIGHT_INSET
                                                        : Metrics::MENU_TEXT_RIGHT_INSET);
    const int submenuIndicatorSpace = item->menuItemType == QStyleOptionMenuItem::SubMenu && !isFileMenu
                                          ? Metrics::MENU_SUBMENU_INDICATOR_SPACE
                                          : Metrics::ZERO_SIZE;
    const QRect textRect = menuItemRect.adjusted(textLeftInset, Metrics::ZERO_INSET,
                                                  -textRightInset - submenuIndicatorSpace,
                                                  Metrics::ZERO_INSET);
    const bool enabled = item->state & State_Enabled;
    const QColor textColor = enabled ? colors.primaryText : colors.disabledText;
    painter->setPen(textColor);
    if (text.shortcut.isEmpty()) {
        if (centerMenuItemText) {
            painter->drawText(menuItemRect, Qt::AlignCenter, text.label);
        } else {
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
        }
    } else {
        QFont shortcutFont = menuShortcutFont(item->font);
        const QFontMetrics shortcutMetrics(shortcutFont);
        const int shortcutWidth = shortcutMetrics.horizontalAdvance(text.shortcut);
        if (isFileMenu) {
            const MenuTextColumns columns = fileMenuTextColumns(*fileMenu, item->font);
            const int shortcutLeft = textRect.left() + columns.labelWidth + menuShortcutGap(widget);
            const QRect labelRect(textRect.left(), textRect.top(), columns.labelWidth, textRect.height());
            const QRect shortcutRect(shortcutLeft, textRect.top(), columns.shortcutWidth, textRect.height());
            painter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
            painter->setFont(shortcutFont);
            QColor shortcutColor = enabled ? colors.secondaryText : colors.disabledText;
            shortcutColor.setAlphaF(shortcutColor.alphaF() * Metrics::MENU_SHORTCUT_OPACITY_MULTIPLIER);
            painter->setPen(shortcutColor);
            painter->drawText(shortcutRect, Qt::AlignVCenter | Qt::AlignRight, text.shortcut);
        } else {
            const QRect shortcutRect(textRect.right() - shortcutWidth + Metrics::ONE_PIXEL, textRect.top(),
                                     shortcutWidth, textRect.height());
            const QRect labelRect = textRect.adjusted(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                                       -shortcutWidth - menuShortcutGap(widget),
                                                       Metrics::ZERO_INSET);
            painter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
            painter->setFont(shortcutFont);
            QColor shortcutColor = enabled ? colors.secondaryText : colors.disabledText;
            shortcutColor.setAlphaF(shortcutColor.alphaF() * Metrics::MENU_SHORTCUT_OPACITY_MULTIPLIER);
            painter->setPen(shortcutColor);
            painter->drawText(shortcutRect, Qt::AlignVCenter | Qt::AlignRight, text.shortcut);
        }
    }
    if (item->menuItemType == QStyleOptionMenuItem::SubMenu) {
        const QSize indicatorSize(Metrics::MENU_SUBMENU_INDICATOR_SIZE,
                                  Metrics::MENU_SUBMENU_INDICATOR_SIZE);
        int indicatorRight = menuItemRect.right() - Metrics::MENU_SUBMENU_INDICATOR_RIGHT_INSET;
        int iconRightShift = Metrics::ZERO_SIZE;
        if (isFileMenu) {
            const MenuTextColumns columns = fileMenuTextColumns(*fileMenu, item->font);
            const int shortcutLeft = textRect.left() + columns.labelWidth + Metrics::MENU_FILE_SHORTCUT_GAP;
            indicatorRight = shortcutLeft + columns.shortcutWidth - Metrics::ONE_PIXEL;
            iconRightShift = Metrics::MENU_SUBMENU_INDICATOR_VISIBLE_RIGHT_SHIFT;
        }
        const QRect indicatorRect(indicatorRight - indicatorSize.width() + Metrics::ONE_PIXEL + iconRightShift,
                                  menuItemRect.center().y() - indicatorSize.height() / Metrics::TWO_PIXELS,
                                  indicatorSize.width(), indicatorSize.height());
        const QIcon::Mode iconMode = enabled ? QIcon::Normal : QIcon::Disabled;
        const QPixmap indicator = iconPixmap(submenuIndicatorIcon(), indicatorSize,
                                             painter->device()->devicePixelRatioF(), iconMode, colors);
        painter->drawPixmap(indicatorRect, indicator);
    }
    painter->restore();
}

int UI::AppStyle::pixelMetric(const PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    if (widget && widget->property("uiFileAssociationCheckBox").toBool() &&
        (metric == PM_IndicatorHeight || metric == PM_IndicatorWidth)) {
        return Metrics::FILE_ASSOCIATION_CHECKBOX_INDICATOR_SIZE;
    }
    if (widget && widget->property("uiConsoleScrollBar").toBool() &&
        metric == PM_ScrollBarExtent) {
        return Metrics::CONSOLE_SCROLLBAR_EXTENT;
    }
    if (widget && widget->property("uiDocumentListScrollBar").toBool()) {
        if (metric == PM_ScrollBarExtent) {
            return Metrics::DOCUMENT_LIST_SCROLLBAR_WIDTH;
        }
        if (metric == PM_ScrollBarSliderMin) {
            return Metrics::DOCUMENT_LIST_SCROLLBAR_MIN_THUMB_LENGTH;
        }
    }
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
    if (hint == SH_Menu_SubMenuPopupDelay && dynamic_cast<const FileMenu *>(widget)) {
        return Metrics::MENU_EXPORT_SUBMENU_POPUP_DELAY_MS;
    }
    if (hint == SH_ScrollBar_Transient && widget &&
        (widget->property("uiDocumentListScrollArea").toBool() ||
         widget->property("uiDocumentListScrollBar").toBool())) {
        return false;
    }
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
    if (widget && widget->property("uiStartPageDocumentListScrollArea").toBool() &&
        element == PE_Frame) {
        painter->save();
        painter->setPen(QPen(QColor(Qt::red), Metrics::ONE_PIXEL));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(QRectF(option->rect).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                          -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL));
        painter->restore();
        return;
    }
    const bool panelActionButton = isFramelessPanelActionButton(widget);
    const bool fileAssociationCheckBox =
        widget && widget->property("uiFileAssociationCheckBox").toBool();
    if (widget && widget->property("uiConsoleEditor").toBool() && element == PE_Frame) {
        const qreal halfBorder = Metrics::CONSOLE_EDITOR_BORDER_WIDTH * Metrics::HALF_PIXEL;
        const QColor borderColor = option->state & State_HasFocus ? colors.accent : colors.panelBorder;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(borderColor, Metrics::CONSOLE_EDITOR_BORDER_WIDTH));
        painter->setBrush(colors.mainWidgetBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(halfBorder, halfBorder,
                                                               -halfBorder, -halfBorder),
                                 Metrics::CONSOLE_EDITOR_RADIUS, Metrics::CONSOLE_EDITOR_RADIUS);
        painter->restore();
        return;
    }
    if (panelActionButton && (element == PE_FrameFocusRect || element == PE_FrameButtonBevel)) {
        return;
    }
    if (fileAssociationCheckBox && element == PE_FrameFocusRect) {
        return;
    }
    if (widget && widget->property("uiSettingsCheckBox").toBool() && element == PE_FrameFocusRect) {
        return;
    }
    if (widget && widget->property("uiSettingsInput").toBool() && element == PE_FrameFocusRect) {
        return;
    }
    if (panelActionButton && element == PE_PanelButtonCommand) {
        const bool enabled = option->state & State_Enabled;
        const bool hovered = option->state & State_MouseOver;
        const bool pressed = option->state & State_Sunken;
        QColor background = colors.surface;
        QColor border = colors.panelBorder;
        if (!enabled) {
            background = colors.disabledSurface;
            border = colors.panelSeparator;
        } else if (pressed) {
            background = colors.surfacePressed;
            border = colors.accent;
        } else if (hovered) {
            background = colors.surfaceSelected;
            border = colors.accent;
        } else if (option->state & State_HasFocus) {
            background = colors.surface;
            border = colors.accent;
        }

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(border, Metrics::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(background);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(Metrics::HALF_PIXEL,
                                                               Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL),
                                 Metrics::BUTTON_RADIUS, Metrics::BUTTON_RADIUS);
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
    if (widget && widget->property("uiSettingsComboPopup").toBool() &&
        element == PE_FrameFocusRect) {
        return;
    }
    if (widget && widget->property("uiSettingsComboPopupSurface").toBool() &&
        (element == PE_Widget || element == PE_Frame || element == PE_PanelMenu)) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(colors.panelBorder);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL),
                                 Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
        painter->restore();
        return;
    }
    if (widget && widget->property("uiSettingsComboPopup").toBool() &&
        element == PE_PanelItemViewItem) {
        if (option->state & (State_Selected | State_MouseOver)) {
            const QColor background = option->state & State_Selected
                                          ? colors.accent
                                          : colors.surfaceHover;
            drawButtonPanel(*painter, option->rect.adjusted(Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                            Metrics::ZERO_INSET,
                                                            -Metrics::MENU_HOVER_HORIZONTAL_INSET,
                                                            -Metrics::ZERO_INSET),
                            background, Metrics::BUTTON_RADIUS, false);
        }
        return;
    }
    if (widget && widget->property("uiSettingsComboPopup").toBool() && element == PE_Widget) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL),
                                 Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
        painter->restore();
        return;
    }
    if (fileAssociationCheckBox && element == PE_IndicatorCheckBox) {
        const QRectF indicator = QRectF(option->rect).adjusted(Metrics::HALF_PIXEL,
                                                               Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL);
        const bool enabled = option->state & State_Enabled;
        const bool checked = option->state & State_On;
        const bool highlighted = option->state & (State_MouseOver | State_HasFocus);
        const QColor borderColor = !enabled ? colors.disabledText
                                            : (checked || highlighted ? colors.accent
                                                                      : colors.primaryText);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(borderColor, Metrics::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(checked ? colors.accent
                                  : (highlighted ? colors.surfaceHover : colors.panelBackground));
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
                                 Metrics::SETTINGS_CHECK_MARK_STROKE_WIDTH, Qt::SolidLine,
                                 Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(checkMark);
        }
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
        QRect menuRect = option->rect;
        if (const auto *fileMenu = dynamic_cast<const FileMenu *>(widget)) {
            menuRect.setWidth(fileMenu->panelWidth(widget->font()));
        } else if (const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget)) {
            const int itemWidth = exportMenuItemWidth(*exportMenu, widget->font());
            const int menuWidth = itemWidth + Metrics::MENU_HORIZONTAL_INSET * Metrics::TWO_PIXELS;
            menuRect.setWidth(qMin(menuRect.width(), menuWidth));
        } else if (const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget)) {
            const int itemWidth = recentFilesMenuItemWidth(*recentFilesMenu, widget->font());
            const int menuWidth = itemWidth + Metrics::MENU_HORIZONTAL_INSET * Metrics::TWO_PIXELS;
            menuRect.setWidth(qMin(menuRect.width(), menuWidth));
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(colors.panelBorder);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(menuRect), Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);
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
        } else if ((state & (State_MouseOver | State_HasFocus)) &&
                   !(widget && widget->property("uiSnapOptionButton").toBool())) {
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
    if (control == CC_ScrollBar && widget && widget->property("uiDocumentListScrollBar").toBool()) {
        const auto *scrollBar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!scrollBar || scrollBar->orientation != Qt::Vertical) {
            return QCommonStyle::subControlRect(control, option, part, widget);
        }

        const QRect bounds = scrollBar->rect;
        const QRect groove = bounds;
        const int range = qMax(Metrics::ZERO_SIZE, scrollBar->maximum - scrollBar->minimum);
        const qint64 contentRange = static_cast<qint64>(range) + scrollBar->pageStep;
        int handleLength = bounds.height();
        if (contentRange > 0 && scrollBar->pageStep > 0) {
            handleLength = static_cast<int>(static_cast<qint64>(bounds.height()) * scrollBar->pageStep / contentRange);
        }
        handleLength = qBound(qMin(Metrics::DOCUMENT_LIST_SCROLLBAR_MIN_THUMB_LENGTH, bounds.height()),
                              handleLength, bounds.height());
        const int handlePosition = sliderPositionFromValue(scrollBar->minimum, scrollBar->maximum,
                                                           scrollBar->sliderPosition,
                                                           bounds.height() - handleLength,
                                                           scrollBar->upsideDown);
        const int handleLeft = bounds.left() +
                               (bounds.width() - Metrics::DOCUMENT_LIST_SCROLLBAR_THUMB_WIDTH) /
                                   Metrics::VERTICAL_CENTER_DIVISOR;
        const QRect handle(handleLeft,
                           bounds.top() + handlePosition, Metrics::DOCUMENT_LIST_SCROLLBAR_THUMB_WIDTH,
                           handleLength);

        switch (part) {
        case SC_ScrollBarGroove:
            return groove;
        case SC_ScrollBarSlider:
            return handle;
        case SC_ScrollBarSubPage:
            return QRect(groove.left(), groove.top(), groove.width(), handle.top() - groove.top());
        case SC_ScrollBarAddPage:
            return QRect(groove.left(), handle.bottom() + Metrics::ONE_PIXEL, groove.width(),
                         groove.bottom() - handle.bottom());
        case SC_ScrollBarSubLine:
        case SC_ScrollBarAddLine:
            return {};
        default:
            break;
        }
    }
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
    if (control == CC_ScrollBar && widget && widget->property("uiDocumentListScrollBar").toBool()) {
        const auto *scrollBar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!scrollBar || scrollBar->orientation != Qt::Vertical) {
            QCommonStyle::drawComplexControl(control, option, painter, widget);
            return;
        }
        const QRect handle = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);
        painter->setBrush(widget->property("uiConsoleScrollBar").toBool()
                              ? colors.mainWidgetBackground
                              : colors.panelBackground);
        painter->drawRect(scrollBar->rect);
        const int trackLeft = scrollBar->rect.left() +
                              (scrollBar->rect.width() - Metrics::DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH) /
                                  Metrics::VERTICAL_CENTER_DIVISOR;
        const QRect track(trackLeft,
                          scrollBar->rect.top(), Metrics::DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH,
                          scrollBar->rect.height());
        painter->setPen(colors.panelSeparator);
        painter->setBrush(colors.tabInactiveBackground);
        painter->drawRoundedRect(QRectF(track).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                        -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL),
                                 Metrics::DOCUMENT_LIST_SCROLLBAR_RADIUS,
                                 Metrics::DOCUMENT_LIST_SCROLLBAR_RADIUS);
        painter->setPen(colors.panelSeparator);
        painter->setPen(colors.panelSeparator);
        painter->setBrush(widget->property("uiConsoleScrollBar").toBool()
                              ? colors.secondaryText
                              : DOCUMENT_SCROLLBAR_THUMB_COLOR);
        painter->drawRoundedRect(handle, Metrics::DOCUMENT_LIST_SCROLLBAR_RADIUS,
                                 Metrics::DOCUMENT_LIST_SCROLLBAR_RADIUS);
        painter->restore();
        return;
    }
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
    const bool danger = enabled && button && button->buttonName() == ButtonName::CloseWindow &&
                        !button->property("uiTabCloseButton").toBool() &&
                        (pressed || tool->state & State_MouseOver);
    const bool createTabButton = button && button->buttonName() == ButtonName::NewDocumentTab;

    if (createTabButton) {
        const QColor& background = pressed ? colors.surfacePressed
                                           : tool->state & State_MouseOver ? colors.surfaceSelected
                                                                           : colors.tabAddBackground;
        drawTopRoundedButtonPanel(*painter, tool->rect, background, Metrics::DOCUMENT_TAB_TOP_RADIUS);
    } else if (danger) {
        const int radius = button && button->property("uiSquareButton").toBool()
                               ? Metrics::ZERO_RADIUS
                               : Metrics::BUTTON_RADIUS;
        const QColor& background = pressed ? colors.dangerPressed : colors.danger;
#ifdef Q_OS_LINUX
        const QWidget *owner = button->window();
        if (button->property("uiSquareButton").toBool() && !owner->isMaximized() && !owner->isFullScreen()) {
            // Extend the other three corners past the clip, rounding only the outer corner.
            constexpr qint32 CORNER = Metrics::WINDOW_CORNER_RADIUS;
            const QRect panel = tool->rect.adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                                    -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL);
            painter->save();
            painter->setClipRect(panel, Qt::IntersectClip);
            drawButtonPanel(*painter, panel.adjusted(-CORNER, 0, 0, CORNER), background, CORNER, false);
            painter->restore();
        } else
#endif
        {
            drawButtonPanel(*painter, tool->rect, background, radius);
        }
    } else {
        drawPrimitive(PE_PanelButtonTool, tool, painter, widget);
    }
    const QColor& foreground = enabled ? colors.primaryText : colors.disabledText;
    drawSymbol(*painter, *tool, danger ? colors.highlightedText : foreground);
    if (widget && widget->property("uiMenuIndicator").toBool()) {
        drawMenuIndicator(*painter, tool->rect, foreground);
    }
}
