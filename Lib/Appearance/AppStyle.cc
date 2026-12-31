#include "AppStyle.h"

#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyleOptionButton>
#include <QStyleOptionComboBox>
#include <QStyleOptionMenuItem>
#include <QStyleOptionSlider>
#include <QStyleOptionToolButton>

#include "../Controls/ToolButton.h"
#include "../Localization/LocalizationTypes.h"
#include "../Localization/TranslationManager.h"
#include "../Menus/BaseConstraintMenu.h"
#include "../Menus/BaseMenu.h"
#include "../Menus/BaseToolsMenu.h"
#include "../Menus/ExportMenu.h"
#include "../Menus/FileMenu.h"
#include "../Menus/RecentFilesMenu.h"
#include "Metrics/DialogMetrics.h"
#include "Metrics/GeometryMetrics.h"
#include "Metrics/MenuMetrics.h"
#include "Metrics/SettingsMetrics.h"
#include "Metrics/StartPageMetrics.h"
#include "Metrics/TabMetrics.h"
#include "Metrics/TimingMetrics.h"
#include "Metrics/ToolMetrics.h"
#include "Metrics/WorkspaceMetrics.h"

namespace {
namespace Metrics = UI::Metrics;

constexpr int ICON_RECOLOR_MIN_PANEL_LIGHTNESS = 180;
const QColor DOCUMENT_SCROLLBAR_THUMB_COLOR(QStringLiteral("#D8D8F6"));

const QIcon &submenuIndicatorIcon() {
    static const QIcon icon(QStringLiteral(":/OurPaint/Icons/Controls/Overflow.svg"));
    return icon;
}

struct MenuItemText {
    QString label;
    QString shortcut;
};

MenuItemText menuItemText(const QString &text) {
    const qsizetype separatorIndex = text.lastIndexOf(QLatin1Char('\t'));
    if (separatorIndex < 0) {
        return {text, QString()};
    }
    return {text.left(separatorIndex), text.mid(separatorIndex + 1)};
}

MenuItemText menuActionText(const QAction &action) {
    MenuItemText text = menuItemText(action.text());
    if (text.shortcut.isEmpty() && !action.shortcut().isEmpty()) {
        text.shortcut = action.shortcut().toString(QKeySequence::NativeText);
    }
    return text;
}

int menuShortcutGap(const QWidget *widget) {
    return dynamic_cast<const UI::FileMenu *>(widget) ? Metrics::Menus::MENU_FILE_SHORTCUT_GAP : Metrics::Menus::MENU_SHORTCUT_GAP;
}

QFont menuShortcutFont(const QFont &font) {
    QFont shortcutFont = font;
    if (shortcutFont.pixelSize() > 0) {
        shortcutFont.setPixelSize(
            qMax(Metrics::Menus::MENU_SHORTCUT_FONT_MINIMUM_SIZE, shortcutFont.pixelSize() - Metrics::Menus::MENU_SHORTCUT_FONT_SIZE_REDUCTION));
    }
    return shortcutFont;
}

int menuActionsTextWidth(const QMenu &menu, const QFont &font, const int shortcutGap) {
    int width = Metrics::Geometry::ZERO_SIZE;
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

int fileMenuItemWidth(const UI::FileMenu &menu, const QFont &font) { return menu.itemContentWidth(font); }

int exportMenuItemWidth(const UI::ExportMenu &menu, const QFont &font) {
    return Metrics::Menus::MENU_EXPORT_TEXT_LEFT_INSET + menuActionsTextWidth(menu, font, Metrics::Menus::MENU_SHORTCUT_GAP) +
           Metrics::Menus::MENU_EXPORT_TEXT_RIGHT_INSET;
}

int recentFilesMenuItemWidth(const UI::RecentFilesMenu &menu, const QFont &font) { return menu.itemContentWidth(font); }

int menuItemTextWidth(const QStyleOptionMenuItem &item, const int shortcutGap) {
    const MenuItemText text = menuItemText(item.text);
    int width = item.fontMetrics.horizontalAdvance(text.label);
    if (!text.shortcut.isEmpty()) {
        width += QFontMetrics(menuShortcutFont(item.font)).horizontalAdvance(text.shortcut) + shortcutGap;
    }
    return width;
}

void drawTabFocus(QPainter &painter, const QRect &rect, const QColor &color) {
    constexpr int INSET = Metrics::Geometry::TWO_PIXELS;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(QPen(color, INSET));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(rect.adjusted(INSET, INSET, -INSET, -INSET), Metrics::Geometry::BUTTON_RADIUS, Metrics::Geometry::BUTTON_RADIUS);
    painter.restore();
}

void drawTabToolFocus(QPainter &painter, const QStyleOptionToolButton &option, const UI::ToolButton *button, const QColor &accent) {
    if (button && (option.state & QStyle::State_HasFocus) &&
        (button->buttonName() == UI::ButtonName::NewDocumentTab || button->property("uiTabCloseButton").toBool())) {
        drawTabFocus(painter, option.rect, accent);
    }
}

void drawButtonPanel(QPainter &painter, const QRect &rect, const QColor &color, const int radius = UI::Metrics::Geometry::BUTTON_RADIUS,
                     const bool inset = true) {
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawRoundedRect(
        inset ? rect.adjusted(Metrics::Geometry::ONE_PIXEL, Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL) : rect,
        radius, radius);
    painter.restore();
}

void drawTopRoundedButtonPanel(QPainter &painter, const QRect &rect, const QColor &color, const int radius) {
    const QRectF panelRect(rect);
    const qreal cornerRadius = qMin(static_cast<qreal>(radius), qMin(panelRect.width() / 2.0, panelRect.height()));
    QPainterPath path;
    path.moveTo(panelRect.left(), panelRect.bottom());
    path.lineTo(panelRect.left(), panelRect.top() + cornerRadius);
    path.quadTo(panelRect.topLeft(), QPointF(panelRect.left() + cornerRadius, panelRect.top()));
    path.lineTo(panelRect.right() - cornerRadius, panelRect.top());
    path.quadTo(panelRect.topRight(), QPointF(panelRect.right(), panelRect.top() + cornerRadius));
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
    if (!qobject_cast<const QPushButton *>(widget) || widget->property("uiSettingsCategoryButton").toBool()) {
        return false;
    }
    for (const QWidget *ancestor = widget; ancestor; ancestor = ancestor->parentWidget()) {
        if (ancestor->property("uiFramelessPanel").toBool()) {
            return true;
        }
    }
    return false;
}

QColor iconTint(const UI::ThemePalette &colors, const QColor &foreground) {
    return colors.panelBackground.lightness() >= ICON_RECOLOR_MIN_PANEL_LIGHTNESS ? foreground : QColor{};
}

void drawSymbol(QPainter &painter, const QStyleOptionToolButton &option, const QColor &color, const UI::ThemePalette &colors,
                UI::Detail::IconPixmapCache &icons) {
    const auto mode = option.state & QStyle::State_Enabled ? QIcon::Normal : QIcon::Disabled;
    const auto scale = painter.device()->devicePixelRatioF();
    const auto state = option.state & QStyle::State_On ? QIcon::On : QIcon::Off;
    const QPixmap symbol = icons.get(option.icon, option.iconSize, scale, mode, state, iconTint(colors, color));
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
    painter.drawPixmap(QRectF(QPointF(target.topLeft()) / scale, QSizeF(target.size()) / scale), symbol, QRectF(symbol.rect()));
}

void drawMenuIndicator(QPainter &painter, const QRect &rect, const QColor &color) {
    const qreal centerX = rect.right() - Metrics::Menus::MENU_INDICATOR_RIGHT_INSET;
    const qreal tipY = rect.bottom() - Metrics::Menus::MENU_INDICATOR_BOTTOM_INSET;
    const qreal halfWidth = Metrics::Menus::MENU_INDICATOR_HALF_WIDTH;
    const qreal baseY = tipY - Metrics::Menus::MENU_INDICATOR_TIP_INSET;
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
}  // namespace

UI::AppStyle::AppStyle(const ThemePalette &palette) : currentPalette_(&palette) {}

QPalette UI::AppStyle::standardPalette() const { return currentPalette_->toQPalette(); }

namespace {
QSize menuItemSize(const QStyleOptionMenuItem &item, const QSize &contentsSize, const QWidget *widget) {
    const auto *fileMenu = dynamic_cast<const UI::FileMenu *>(widget);
    const auto *menu = dynamic_cast<const QMenu *>(widget);
    const auto *recent = dynamic_cast<const UI::RecentFilesMenu *>(widget);
    const bool wideMenu = dynamic_cast<const UI::ExportMenu *>(widget) || recent;
    const bool toolMenu = dynamic_cast<const UI::BaseToolsMenu *>(widget) || dynamic_cast<const UI::BaseConstraintMenu *>(widget);
    const bool separator = item.menuItemType == QStyleOptionMenuItem::Separator;
    const int gap = menuShortcutGap(widget);
    int extra = Metrics::Menus::MENU_TEXT_WIDTH_EXTRA;
    int width = contentsSize.width();
    if (fileMenu) {
        const auto columns = fileMenu->textColumns(item.font);
        width = columns.labelWidth + gap + columns.shortcutWidth;
        extra = Metrics::Menus::MENU_FILE_TEXT_WIDTH_EXTRA;
    } else if (recent) {
        width = recent->itemContentWidth(item.font);
        extra = 0;
    } else if (wideMenu && menu) {
        width = menuActionsTextWidth(*menu, item.font, gap);
        extra = Metrics::Menus::MENU_EXPORT_TEXT_WIDTH_EXTRA;
    } else if (toolMenu && menu) {
        if (!separator) {
            return QSize(menuItemTextWidth(item, gap) + extra,
                         qMax(Metrics::Menus::MENU_TOOL_ITEM_MINIMUM_HEIGHT, item.fontMetrics.height() + Metrics::Menus::MENU_TOOL_ITEM_VERTICAL_TEXT_INSET));
        }
        width = menuActionsTextWidth(*menu, item.font, gap);
    } else if (!separator) {
        width = menuItemTextWidth(item, gap);
        if (item.menuItemType == QStyleOptionMenuItem::SubMenu) {
            width += Metrics::Menus::MENU_SUBMENU_INDICATOR_SPACE;
        }
    }
    if (!fileMenu && !wideMenu && widget && widget->property("uiTabContextMenu").toBool()) {
        extra = Metrics::Menus::TAB_CONTEXT_MENU_TEXT_WIDTH_EXTRA;
    }
    const int height = separator ? Metrics::Menus::MENU_SEPARATOR_HEIGHT
                                 : qMax(Metrics::Menus::MENU_ITEM_MINIMUM_HEIGHT, item.fontMetrics.height() + Metrics::Menus::MENU_ITEM_VERTICAL_TEXT_INSET);
    return QSize(width + extra, height);
}
}  // namespace

QSize UI::AppStyle::sizeFromContents(const ContentsType type, const QStyleOption *option, const QSize &contentsSize, const QWidget *widget) const {
    if (type == CT_ComboBox || type == CT_SpinBox || type == CT_LineEdit || type == CT_PushButton) {
        const auto size = QCommonStyle::sizeFromContents(type, option, contentsSize, widget);
        return size.expandedTo(QSize(Metrics::Geometry::ZERO_INSET, Metrics::Menus::MENU_ITEM_MINIMUM_HEIGHT));
    }
    const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (type == CT_MenuItem && item) {
        return menuItemSize(*item, contentsSize, widget);
    }
    return QCommonStyle::sizeFromContents(type, option, contentsSize, widget);
}

void UI::AppStyle::drawControl(const ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    if (element == CE_PushButtonLabel && drawButtonLabel(element, option, painter, widget)) {
        return;
    }
    if (element == CE_ToolButtonLabel && drawNavigationLabel(element, option, painter, widget)) {
        return;
    }
    const auto *item = qstyleoption_cast<const QStyleOptionMenuItem *>(option);
    if (element != CE_MenuItem || !item || !painter) {
        QCommonStyle::drawControl(element, option, painter, widget);
        return;
    }
    drawMenuItem(item, painter, widget);
}

bool UI::AppStyle::drawButtonLabel(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    if (element == CE_PushButtonLabel && option && painter && widget && widget->property("uiSettingsCategoryButton").toBool()) {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (button) {
            painter->save();
            painter->setPen(button->state & State_Enabled ? currentPalette_->primaryText : currentPalette_->disabledText);
            painter->drawText(button->rect.adjusted(Metrics::Menus::MENU_BUTTON_TEXT_LEFT_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                                    Metrics::Geometry::ZERO_INSET),
                              Qt::AlignVCenter | Qt::AlignLeft, button->text);
            painter->restore();
            return true;
        }
    }
    if (element == CE_PushButtonLabel && option && painter && widget && widget->property("uiTabNameButton").toBool()) {
        const auto *button = qstyleoption_cast<const QStyleOptionButton *>(option);
        if (button) {
            painter->save();
            QColor textColor = button->state & State_Enabled ? currentPalette_->primaryText : currentPalette_->disabledText;
            if ((button->state & State_Enabled) && widget->property("uiTabHovered").toBool()) {
                textColor = textColor.lighter(Metrics::Tabs::DOCUMENT_TAB_HOVER_TEXT_LIGHTENING);
            }
            painter->setPen(textColor);
            if (button->state & State_HasFocus) {
                drawTabFocus(*painter, button->rect, currentPalette_->accent);
            }
            painter->drawText(button->rect, Qt::AlignCenter, button->text);
            painter->restore();
            return true;
        }
    }
    return false;
}

bool UI::AppStyle::drawNavigationLabel(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    if (element == CE_ToolButtonLabel && option && painter && widget && widget->property("uiNavigationButton").toBool()) {
        const auto *toolButton = qstyleoption_cast<const QStyleOptionToolButton *>(option);
        if (toolButton) {
            painter->save();
            const bool enabled = toolButton->state & State_Enabled;
            const QColor textColor = enabled ? currentPalette_->primaryText : currentPalette_->disabledText;
            const bool hasIcon = !toolButton->icon.isNull();
            const int iconSize = hasIcon ? toolButton->iconSize.width() : Metrics::Geometry::ZERO_SPACING;
            const int iconTextGap = !hasIcon || toolButton->text.isEmpty() ? Metrics::Geometry::ZERO_SPACING : Metrics::Tools::TOOL_NAVIGATION_BUTTON_ICON_GAP;
            const int contentWidth = iconSize + iconTextGap + toolButton->fontMetrics.horizontalAdvance(toolButton->text);
            const int availableWidth = toolButton->rect.width() - Metrics::Geometry::TWO_PIXELS * Metrics::Tools::TOOL_NAVIGATION_BUTTON_HORIZONTAL_INSET;
            const int left = toolButton->rect.left() + Metrics::Tools::TOOL_NAVIGATION_BUTTON_HORIZONTAL_INSET + (availableWidth - contentWidth) / 2;
            const QRect iconRect(left, toolButton->rect.center().y() - iconSize / 2, iconSize, iconSize);
            if (!toolButton->icon.isNull()) {
                toolButton->icon.paint(painter, iconRect, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled,
                                       toolButton->state & State_On ? QIcon::On : QIcon::Off);
            }
            painter->setPen(textColor);
            painter->setFont(toolButton->font);
            const QRect textRect(left + iconSize + iconTextGap, toolButton->rect.top(), toolButton->rect.right() - left - iconSize - iconTextGap + 1,
                                 toolButton->rect.height());
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, toolButton->text);
            painter->restore();
            return true;
        }
    }
    return false;
}

void UI::AppStyle::drawMenuItem(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
    const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget);
    const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget);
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
        painter->drawLine(menuItemRect.left() + Metrics::Menus::MENU_SEPARATOR_HORIZONTAL_INSET, y,
                          menuItemRect.right() - Metrics::Menus::MENU_SEPARATOR_HORIZONTAL_INSET, y);
        painter->restore();
        return;
    }
    if (item->state & State_Selected) {
        drawButtonPanel(*painter,
                        menuItemRect.adjusted(Metrics::Menus::MENU_HOVER_HORIZONTAL_INSET, Metrics::Menus::MENU_HOVER_VERTICAL_INSET,
                                              -Metrics::Menus::MENU_HOVER_HORIZONTAL_INSET, -Metrics::Menus::MENU_HOVER_VERTICAL_INSET),
                        colors.surfaceHover);
    }
    drawMenuContent(item, painter, widget, menuItemRect);
    painter->restore();
}

namespace {
void drawMenuIndicator(const QStyleOptionMenuItem &item, const QRect &row, QPainter &painter, const UI::ThemePalette &palette) {
    if (item.checkType == QStyleOptionMenuItem::NotCheckable) {
        return;
    }
    const bool badge = !item.icon.isNull();
    if (badge && !item.checked) {
        return;
    }
    constexpr int SIZE = 14;
    constexpr int BADGE_SIZE = 10;
    constexpr int DOT_INSET = 3;
    const int side = badge ? BADGE_SIZE : SIZE;
    const int offset = badge ? BADGE_SIZE : 0;
    const QRectF box(row.left() + Metrics::Menus::MENU_ICON_LEFT_INSET + offset, row.center().y() - side / 2 + offset / 2, side, side);
    const auto ink = item.state & QStyle::State_Enabled ? palette.primaryText : palette.disabledText;
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(ink);
    painter.setBrush(palette.panelBackground);
    if (item.checkType == QStyleOptionMenuItem::Exclusive) {
        painter.drawEllipse(box);
        if (item.checked) {
            painter.setBrush(ink);
            painter.drawEllipse(box.adjusted(DOT_INSET, DOT_INSET, -DOT_INSET, -DOT_INSET));
        }
    } else {
        painter.drawRect(box);
        if (item.checked) {
            constexpr qreal STROKE = 1.8;
            QPainterPath tick;
            const auto inner = box.adjusted(2, 2, -2, -2);
            tick.moveTo(inner.left(), inner.center().y());
            tick.lineTo(box.center().x() - 1, inner.bottom() - 1);
            tick.lineTo(inner.right(), inner.top() + 1);
            painter.setPen(QPen(ink, STROKE, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(tick);
        }
    }
    painter.restore();
}
}  // namespace

void UI::AppStyle::drawMenuIcon(const QStyleOptionMenuItem *item, QPainter *painter, const QRect &menuItemRect, const QString &label, bool isFileMenu) const {
    const auto &colors = *currentPalette_;
    const bool isRecentFilesAction = isFileMenu && label == TranslationManager::translatedText(TextId::FileRecentFiles);
    const int menuIconSize =
        isRecentFilesAction ? Metrics::Menus::MENU_RECENT_FILES_ICON_SIZE : (isFileMenu ? Metrics::Menus::MENU_FILE_ICON_SIZE : Metrics::Menus::MENU_ICON_SIZE);
    const int menuIconVerticalInset = isFileMenu ? menuIconSize / Metrics::Geometry::TWO_PIXELS : Metrics::Menus::MENU_ICON_VERTICAL_INSET;
    const QRect iconRect(menuItemRect.left() + Metrics::Menus::MENU_ICON_LEFT_INSET, menuItemRect.center().y() - menuIconVerticalInset, menuIconSize,
                         menuIconSize);
    const bool enabled = item->state & State_Enabled;
    const auto pixmap = icons_.get(item->icon, iconRect.size(), painter->device()->devicePixelRatioF(), enabled ? QIcon::Normal : QIcon::Disabled,
                                   item->checked ? QIcon::On : QIcon::Off, iconTint(colors, enabled ? colors.primaryText : colors.disabledText));
    painter->drawPixmap(iconRect, pixmap);
}

void UI::AppStyle::drawMenuContent(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget, const QRect &menuItemRect) const {
    const auto &colors = *currentPalette_;
    const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
    const MenuItemText text = menuItemText(item->text);
    const bool enabled = item->state & State_Enabled;
    if (!item->icon.isNull()) {
        drawMenuIcon(item, painter, menuItemRect, text.label, fileMenu != nullptr);
    }
    drawMenuIndicator(*item, menuItemRect, *painter, colors);
    const auto textRect = menuTextRect(item, widget, menuItemRect);
    painter->setPen(enabled ? colors.primaryText : colors.disabledText);
    if (text.shortcut.isEmpty()) {
        if (widget && widget->property("uiMenuItemTextCentered").toBool()) {
            painter->drawText(menuItemRect, Qt::AlignCenter, text.label);
        } else {
            painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
        }
    } else {
        const auto shortcutFont = menuShortcutFont(item->font);
        const int gap = menuShortcutGap(widget);
        const auto columns = fileMenu ? fileMenu->textColumns(item->font) : UI::FileMenu::TextColumns{};
        const int shortcutWidth = fileMenu ? columns.shortcutWidth : QFontMetrics(shortcutFont).horizontalAdvance(text.shortcut);
        const int labelWidth = fileMenu ? columns.labelWidth : textRect.width() - shortcutWidth - gap;
        const QRect labelRect(textRect.left(), textRect.top(), labelWidth, textRect.height());
        const QRect shortcutRect(textRect.left() + labelWidth + gap, textRect.top(), shortcutWidth, textRect.height());
        painter->drawText(labelRect, Qt::AlignVCenter | Qt::AlignLeft, text.label);
        painter->setFont(shortcutFont);
        QColor shortcutColor = enabled ? colors.secondaryText : colors.disabledText;
        shortcutColor.setAlphaF(shortcutColor.alphaF() * Metrics::Menus::MENU_SHORTCUT_OPACITY_MULTIPLIER);
        painter->setPen(shortcutColor);
        painter->drawText(shortcutRect, Qt::AlignVCenter | Qt::AlignRight, text.shortcut);
    }
    if (item->menuItemType == QStyleOptionMenuItem::SubMenu) {
        drawSubmenuIndicator(item, painter, widget, menuItemRect, textRect);
    }
}

void UI::AppStyle::drawSubmenuIndicator(const QStyleOptionMenuItem *item, QPainter *painter, const QWidget *widget, const QRect &menuItemRect,
                                        const QRect &textRect) const {
    const auto &colors = *currentPalette_;
    const bool enabled = item->state & State_Enabled;
    const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
    const QSize indicatorSize(Metrics::Menus::MENU_SUBMENU_INDICATOR_SIZE, Metrics::Menus::MENU_SUBMENU_INDICATOR_SIZE);
    int indicatorRight = menuItemRect.right() - Metrics::Menus::MENU_SUBMENU_INDICATOR_RIGHT_INSET;
    int iconRightShift = Metrics::Geometry::ZERO_SIZE;
    if (fileMenu) {
        const auto columns = fileMenu->textColumns(item->font);
        const int shortcutLeft = textRect.left() + columns.labelWidth + Metrics::Menus::MENU_FILE_SHORTCUT_GAP;
        indicatorRight = shortcutLeft + columns.shortcutWidth - Metrics::Geometry::ONE_PIXEL;
        iconRightShift = Metrics::Menus::MENU_SUBMENU_INDICATOR_VISIBLE_RIGHT_SHIFT;
    }
    const QRect indicatorRect(indicatorRight - indicatorSize.width() + Metrics::Geometry::ONE_PIXEL + iconRightShift,
                              menuItemRect.center().y() - indicatorSize.height() / Metrics::Geometry::TWO_PIXELS, indicatorSize.width(),
                              indicatorSize.height());
    const QIcon::Mode iconMode = enabled ? QIcon::Normal : QIcon::Disabled;
    const QPixmap indicator = icons_.get(submenuIndicatorIcon(), indicatorSize, painter->device()->devicePixelRatioF(), iconMode, QIcon::Off,
                                         iconTint(colors, enabled ? colors.primaryText : colors.disabledText));
    painter->drawPixmap(indicatorRect, indicator);
}

QRect UI::AppStyle::menuTextRect(const QStyleOptionMenuItem *item, const QWidget *widget, const QRect &menuItemRect) const {
    const auto *fileMenu = dynamic_cast<const FileMenu *>(widget);
    const bool isFileMenu = fileMenu != nullptr;
    const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget);
    const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget);
    const bool isTabContextMenu = widget && widget->property("uiTabContextMenu").toBool();
    const int textLeftInset = isFileMenu ? Metrics::Menus::MENU_FILE_TEXT_LEFT_INSET
                                         : ((exportMenu || recentFilesMenu)
                                                ? Metrics::Menus::MENU_EXPORT_TEXT_LEFT_INSET
                                                : (isTabContextMenu ? Metrics::Menus::TAB_CONTEXT_MENU_TEXT_LEFT_INSET : Metrics::Menus::MENU_TEXT_LEFT_INSET));
    const int textRightInset = isFileMenu
                                   ? Metrics::Menus::MENU_FILE_TEXT_RIGHT_INSET
                                   : ((exportMenu || recentFilesMenu) ? Metrics::Menus::MENU_EXPORT_TEXT_RIGHT_INSET : Metrics::Menus::MENU_TEXT_RIGHT_INSET);
    const int submenuIndicatorSpace =
        item->menuItemType == QStyleOptionMenuItem::SubMenu && !isFileMenu ? Metrics::Menus::MENU_SUBMENU_INDICATOR_SPACE : Metrics::Geometry::ZERO_SIZE;
    const int left = item->checkType == QStyleOptionMenuItem::NotCheckable ? textLeftInset : qMax(textLeftInset, Metrics::Menus::MENU_FILE_TEXT_LEFT_INSET);
    return menuItemRect.adjusted(left, Metrics::Geometry::ZERO_INSET, -textRightInset - submenuIndicatorSpace, Metrics::Geometry::ZERO_INSET);
}

int UI::AppStyle::pixelMetric(const PixelMetric metric, const QStyleOption *option, const QWidget *widget) const {
    if (widget && widget->property("uiFileAssociationCheckBox").toBool() && (metric == PM_IndicatorHeight || metric == PM_IndicatorWidth)) {
        return Metrics::Dialogs::FILE_ASSOCIATION_CHECKBOX_INDICATOR_SIZE;
    }
    if (widget && widget->property("uiConsoleScrollBar").toBool() && metric == PM_ScrollBarExtent) {
        return Metrics::Workspace::CONSOLE_SCROLLBAR_EXTENT;
    }
    if (widget && widget->property("uiDocumentListScrollBar").toBool()) {
        if (metric == PM_ScrollBarExtent) {
            return Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_WIDTH;
        }
        if (metric == PM_ScrollBarSliderMin) {
            return Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_MIN_THUMB_LENGTH;
        }
    }
    switch (metric) {
        case PM_SliderThickness:
        case PM_SliderLength:
            return Metrics::Settings::SETTINGS_SLIDER_HANDLE_LENGTH;
        case PM_IndicatorHeight:
        case PM_IndicatorWidth:
            return Metrics::Menus::MENU_INDICATOR_HEIGHT;
        case PM_CheckBoxLabelSpacing:
            return Metrics::Geometry::CHECKBOX_LABEL_SPACING;
        case PM_ButtonMargin:
        case PM_LayoutHorizontalSpacing:
        case PM_LayoutVerticalSpacing:
            return Metrics::Geometry::ITEM_SPACING;
        case PM_DefaultFrameWidth:
            return Metrics::Geometry::ONE_PIXEL;
        case PM_MenuPanelWidth:
            if (dynamic_cast<const BaseMenu *>(widget)) {
                return Metrics::Geometry::ZERO_INSET;
            }
            break;
        default:
            break;
    }
    return QCommonStyle::pixelMetric(metric, option, widget);
}

int UI::AppStyle::styleHint(const StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *returnData) const {
    if (hint == SH_Menu_SubMenuPopupDelay && dynamic_cast<const FileMenu *>(widget)) {
        return Metrics::Timing::MENU_EXPORT_SUBMENU_POPUP_DELAY_MS;
    }
    if (hint == SH_ScrollBar_Transient && widget &&
        (widget->property("uiDocumentListScrollArea").toBool() || widget->property("uiDocumentListScrollBar").toBool())) {
        return false;
    }
    if (hint == SH_Menu_MouseTracking && dynamic_cast<const BaseMenu *>(widget)) {
        return true;
    }
    return QCommonStyle::styleHint(hint, option, widget, returnData);
}

void UI::AppStyle::drawPrimitive(const PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    if (!option || !painter) {
        return;
    }
    if (drawEditorFrame(element, option, painter, widget) || drawPanelButton(element, option, painter, widget) ||
        drawSettingsField(element, option, painter, widget) || drawComboPopup(element, option, painter, widget) ||
        drawAssociationCheckBox(element, option, painter, widget) || drawSettingsCheckBox(element, option, painter, widget) ||
        drawMenuPanel(element, option, painter, widget) || drawButtonSurface(element, option, painter, widget)) {
        return;
    }
    QCommonStyle::drawPrimitive(element, option, painter, widget);
}

bool UI::AppStyle::drawEditorFrame(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (widget && widget->property("uiStartPageDocumentListScrollArea").toBool() && element == PE_Frame) {
        painter->save();
        painter->setPen(QPen(QColor(Qt::red), Metrics::Geometry::ONE_PIXEL));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(
            QRectF(option->rect)
                .adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL));
        painter->restore();
        return true;
    }
    if (widget && widget->property("uiConsoleEditor").toBool() && element == PE_Frame) {
        const qreal halfBorder = Metrics::Workspace::CONSOLE_EDITOR_BORDER_WIDTH * Metrics::Geometry::HALF_PIXEL;
        const QColor borderColor = option->state & State_HasFocus ? colors.accent : colors.panelBorder;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(borderColor, Metrics::Workspace::CONSOLE_EDITOR_BORDER_WIDTH));
        painter->setBrush(colors.mainWidgetBackground);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(halfBorder, halfBorder, -halfBorder, -halfBorder), Metrics::Workspace::CONSOLE_EDITOR_RADIUS,
                                 Metrics::Workspace::CONSOLE_EDITOR_RADIUS);
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawPanelButton(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const bool fileAssociationCheckBox = widget && widget->property("uiFileAssociationCheckBox").toBool();
    const bool panelActionButton = isFramelessPanelActionButton(widget);
    const auto &colors = *currentPalette_;
    if (panelActionButton && (element == PE_FrameFocusRect || element == PE_FrameButtonBevel)) {
        return true;
    }
    if (fileAssociationCheckBox && element == PE_FrameFocusRect) {
        return true;
    }
    if (widget && widget->property("uiSettingsCheckBox").toBool() && element == PE_FrameFocusRect) {
        return true;
    }
    if (widget && widget->property("uiSettingsInput").toBool() && element == PE_FrameFocusRect) {
        return true;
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
        painter->setPen(QPen(border, Metrics::Settings::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(background);
        painter->drawRoundedRect(
            QRectF(option->rect)
                .adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL),
            Metrics::Geometry::BUTTON_RADIUS, Metrics::Geometry::BUTTON_RADIUS);
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawSettingsField(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (widget && widget->property("uiSettingsCategoryButton").toBool() && element == PE_PanelButtonCommand) {
        if (option->state & State_On) {
            drawButtonPanel(*painter, option->rect, colors.surfaceSelected, Metrics::Geometry::BUTTON_RADIUS, false);
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(option->state & State_Enabled ? colors.accent : colors.disabledSurface);
            painter->drawRoundedRect(
                QRectF(option->rect.left(), option->rect.top() + Metrics::Settings::SETTINGS_CATEGORY_INDICATOR_TOP_INSET,
                       Metrics::Settings::SETTINGS_CATEGORY_INDICATOR_WIDTH,
                       qMax(Metrics::Geometry::ZERO_INSET, option->rect.height() - Metrics::Settings::SETTINGS_CATEGORY_INDICATOR_BOTTOM_INSET)),
                Metrics::Settings::SETTINGS_CATEGORY_INDICATOR_RADIUS, Metrics::Settings::SETTINGS_CATEGORY_INDICATOR_RADIUS);
            painter->restore();
        } else if (option->state & State_MouseOver) {
            drawButtonPanel(*painter, option->rect, colors.surfaceHover, Metrics::Geometry::BUTTON_RADIUS, false);
        }
        return true;
    }
    if (widget && widget->property("uiSettingsInput").toBool() && (element == PE_Frame || element == PE_FrameLineEdit || element == PE_PanelLineEdit)) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        const QColor borderColor = option->state & State_HasFocus ? colors.accent : colors.panelBorder;
        painter->setPen(QPen(borderColor, Metrics::Settings::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(option->rect)
                                     .adjusted(Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL, Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL,
                                               -Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL, -Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL),
                                 Metrics::Settings::SETTINGS_INPUT_RADIUS, Metrics::Settings::SETTINGS_INPUT_RADIUS);
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawComboPopup(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (widget && widget->property("uiSettingsComboPopup").toBool() && element == PE_FrameFocusRect) {
        return true;
    }
    if (widget && widget->property("uiSettingsComboPopupSurface").toBool() && (element == PE_Widget || element == PE_Frame || element == PE_PanelMenu)) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(colors.panelBorder);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(
            QRectF(option->rect)
                .adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL),
            Metrics::Menus::MENU_RADIUS, Metrics::Menus::MENU_RADIUS);
        painter->restore();
        return true;
    }
    if (widget && widget->property("uiSettingsComboPopup").toBool() && element == PE_PanelItemViewItem) {
        if (option->state & (State_Selected | State_MouseOver)) {
            const QColor background = option->state & State_Selected ? colors.accent : colors.surfaceHover;
            drawButtonPanel(*painter,
                            option->rect.adjusted(Metrics::Menus::MENU_HOVER_HORIZONTAL_INSET, Metrics::Geometry::ZERO_INSET,
                                                  -Metrics::Menus::MENU_HOVER_HORIZONTAL_INSET, -Metrics::Geometry::ZERO_INSET),
                            background, Metrics::Geometry::BUTTON_RADIUS, false);
        }
        return true;
    }
    if (widget && widget->property("uiSettingsComboPopup").toBool() && element == PE_Widget) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(Qt::NoPen);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(
            QRectF(option->rect)
                .adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL),
            Metrics::Menus::MENU_RADIUS, Metrics::Menus::MENU_RADIUS);
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawAssociationCheckBox(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const bool fileAssociationCheckBox = widget && widget->property("uiFileAssociationCheckBox").toBool();
    const auto &colors = *currentPalette_;
    if (fileAssociationCheckBox && element == PE_IndicatorCheckBox) {
        const QRectF indicator =
            QRectF(option->rect)
                .adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL);
        const bool enabled = option->state & State_Enabled;
        const bool checked = option->state & State_On;
        const bool highlighted = option->state & (State_MouseOver | State_HasFocus);
        const QColor borderColor = !enabled ? colors.disabledText : (checked || highlighted ? colors.accent : colors.primaryText);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(borderColor, Metrics::Settings::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(checked ? colors.accent : (highlighted ? colors.surfaceHover : colors.panelBackground));
        painter->drawRoundedRect(indicator, Metrics::Settings::SETTINGS_INDICATOR_RADIUS, Metrics::Settings::SETTINGS_INDICATOR_RADIUS);
        if (checked) {
            QPainterPath checkMark;
            checkMark.moveTo(indicator.left() + Metrics::Settings::SETTINGS_CHECK_MARK_FIRST_POINT_OFFSET, indicator.center().y());
            checkMark.lineTo(indicator.left() + Metrics::Settings::SETTINGS_CHECK_MARK_SECOND_POINT_OFFSET,
                             indicator.bottom() - Metrics::Settings::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            checkMark.lineTo(indicator.right() - Metrics::Settings::SETTINGS_CHECK_MARK_HORIZONTAL_END_INSET,
                             indicator.top() + Metrics::Settings::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            painter->setPen(QPen(enabled ? colors.highlightedText : colors.disabledText, Metrics::Settings::SETTINGS_CHECK_MARK_STROKE_WIDTH, Qt::SolidLine,
                                 Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(checkMark);
        }
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawSettingsCheckBox(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (widget && widget->property("uiSettingsCheckBox").toBool() && element == PE_IndicatorCheckBox) {
        const QRectF indicator(QRectF(option->rect).center().x() - Metrics::Settings::SETTINGS_INDICATOR_HALF_SIZE,
                               QRectF(option->rect).center().y() - Metrics::Settings::SETTINGS_INDICATOR_HALF_SIZE, Metrics::Settings::SETTINGS_INDICATOR_SIZE,
                               Metrics::Settings::SETTINGS_INDICATOR_SIZE);
        const bool enabled = option->state & State_Enabled;
        const bool checked = option->state & State_On;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(enabled ? (checked ? colors.accent : colors.panelBorder) : colors.disabledText, Metrics::Settings::SETTINGS_BORDER_STROKE_WIDTH));
        painter->setBrush(checked ? colors.accent : colors.panelBackground);
        painter->drawRoundedRect(indicator, Metrics::Settings::SETTINGS_INDICATOR_RADIUS, Metrics::Settings::SETTINGS_INDICATOR_RADIUS);
        if (checked) {
            QPainterPath checkMark;
            checkMark.moveTo(indicator.left() + Metrics::Settings::SETTINGS_CHECK_MARK_FIRST_POINT_OFFSET, indicator.center().y());
            checkMark.lineTo(indicator.left() + Metrics::Settings::SETTINGS_CHECK_MARK_SECOND_POINT_OFFSET,
                             indicator.bottom() - Metrics::Settings::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            checkMark.lineTo(indicator.right() - Metrics::Settings::SETTINGS_CHECK_MARK_HORIZONTAL_END_INSET,
                             indicator.top() + Metrics::Settings::SETTINGS_CHECK_MARK_VERTICAL_INSET);
            painter->setPen(QPen(enabled ? colors.highlightedText : colors.disabledText, Metrics::Settings::SETTINGS_CHECK_MARK_STROKE_WIDTH, Qt::SolidLine,
                                 Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(checkMark);
        }
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawMenuPanel(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (widget && widget->property("uiTransparentControlFrame").toBool() &&
        (element == PE_PanelLineEdit || element == PE_FrameLineEdit || element == PE_Frame || element == PE_FrameFocusRect || element == PE_FrameButtonBevel)) {
        return true;
    }
    if (element == PE_PanelMenu) {
        QRect menuRect = option->rect;
        if (const auto *fileMenu = dynamic_cast<const FileMenu *>(widget)) {
            menuRect.setWidth(fileMenu->panelWidth(widget->font()));
        } else if (const auto *exportMenu = dynamic_cast<const ExportMenu *>(widget)) {
            const int itemWidth = exportMenuItemWidth(*exportMenu, widget->font());
            const int menuWidth = itemWidth + Metrics::Menus::MENU_HORIZONTAL_INSET * Metrics::Geometry::TWO_PIXELS;
            menuRect.setWidth(qMin(menuRect.width(), menuWidth));
        } else if (const auto *recentFilesMenu = dynamic_cast<const RecentFilesMenu *>(widget)) {
            const int itemWidth = recentFilesMenuItemWidth(*recentFilesMenu, widget->font());
            const int menuWidth = itemWidth + Metrics::Menus::MENU_HORIZONTAL_INSET * Metrics::Geometry::TWO_PIXELS;
            menuRect.setWidth(qMin(menuRect.width(), menuWidth));
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(colors.panelBorder);
        painter->setBrush(colors.panelBackground);
        painter->drawRoundedRect(QRectF(menuRect), Metrics::Menus::MENU_RADIUS, Metrics::Menus::MENU_RADIUS);
        painter->restore();
        return true;
    }
    return false;
}

bool UI::AppStyle::drawButtonSurface(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    if (element == PE_PanelButtonCommand && widget && widget->property("uiTabNameButton").toBool()) {
        return true;
    }
    if (element == PE_PanelButtonCommand && widget && widget->property("uiTransparentButton").toBool()) {
        return true;
    }
    if (element == PE_PanelTipLabel) {
        painter->save();
        painter->setPen(colors.surfaceHover);
        painter->setBrush(colors.mainWidgetBackground);
        painter->drawRect(
            option->rect.adjusted(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, -Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL));
        painter->restore();
        return true;
    }
    if (element == PE_PanelButtonCommand || element == PE_PanelButtonTool) {
        drawButtonBackground(option, painter, widget);
        return true;
    }
    return false;
}

QRect UI::AppStyle::subControlRect(const ComplexControl control, const QStyleOptionComplex *option, const SubControl part, const QWidget *widget) const {
    if (control == CC_ScrollBar && widget && widget->property("uiDocumentListScrollBar").toBool()) {
        const auto *scrollBar = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (!scrollBar || scrollBar->orientation != Qt::Vertical) {
            return QCommonStyle::subControlRect(control, option, part, widget);
        }

        const QRect bounds = scrollBar->rect;
        const QRect groove = bounds;
        const int range = qMax(Metrics::Geometry::ZERO_SIZE, scrollBar->maximum - scrollBar->minimum);
        const qint64 contentRange = static_cast<qint64>(range) + scrollBar->pageStep;
        int handleLength = bounds.height();
        if (contentRange > 0 && scrollBar->pageStep > 0) {
            handleLength = static_cast<int>(static_cast<qint64>(bounds.height()) * scrollBar->pageStep / contentRange);
        }
        handleLength = qBound(qMin(Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_MIN_THUMB_LENGTH, bounds.height()), handleLength, bounds.height());
        const int handlePosition =
            sliderPositionFromValue(scrollBar->minimum, scrollBar->maximum, scrollBar->sliderPosition, bounds.height() - handleLength, scrollBar->upsideDown);
        const int handleLeft =
            bounds.left() + (bounds.width() - Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_THUMB_WIDTH) / Metrics::Geometry::VERTICAL_CENTER_DIVISOR;
        const QRect handle(handleLeft, bounds.top() + handlePosition, Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_THUMB_WIDTH, handleLength);

        switch (part) {
            case SC_ScrollBarGroove:
                return groove;
            case SC_ScrollBarSlider:
                return handle;
            case SC_ScrollBarSubPage:
                return QRect(groove.left(), groove.top(), groove.width(), handle.top() - groove.top());
            case SC_ScrollBarAddPage:
                return QRect(groove.left(), handle.bottom() + Metrics::Geometry::ONE_PIXEL, groove.width(), groove.bottom() - handle.bottom());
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
                return {bounds.left(), center - Metrics::Settings::SETTINGS_SLIDER_GROOVE_TOP_INSET, bounds.width(),
                        Metrics::Settings::SETTINGS_SLIDER_GROOVE_HEIGHT};
            }
            if (part == SC_SliderHandle) {
                const int length = qMin(bounds.width(), pixelMetric(PM_SliderLength, option, widget));
                const int offset =
                    sliderPositionFromValue(slider->minimum, slider->maximum, slider->sliderPosition, bounds.width() - length, slider->upsideDown);
                return {bounds.left() + offset, center - Metrics::Settings::SETTINGS_SLIDER_HANDLE_CENTER_OFFSET, length,
                        Metrics::Settings::SETTINGS_SLIDER_HANDLE_HEIGHT};
            }
        }
    }
    const QRect rect = QCommonStyle::subControlRect(control, option, part, widget);
    if ((control == CC_SpinBox && part == SC_SpinBoxEditField) || (control == CC_ComboBox && part == SC_ComboBoxEditField)) {
        return rect.adjusted(Metrics::Settings::SETTINGS_INPUT_LEFT_INSET, Metrics::Settings::SETTINGS_INPUT_TOP_INSET,
                             -Metrics::Settings::SETTINGS_INPUT_RIGHT_INSET, -Metrics::Settings::SETTINGS_INPUT_BOTTOM_INSET);
    }
    return rect;
}

void UI::AppStyle::drawComplexControl(const ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    if (!option || !painter) {
        return;
    }
    if (control == CC_ScrollBar && widget && widget->property("uiDocumentListScrollBar").toBool()) {
        drawScrollBar(option, painter, widget);
        return;
    }
    if (control == CC_ComboBox || control == CC_SpinBox) {
        drawInputArrows(control, option, painter, widget);
        return;
    }
    const auto &colors = *currentPalette_;
    if (control == CC_Slider && widget && widget->property("uiSettingsSlider").toBool()) {
        const auto *slider = qstyleoption_cast<const QStyleOptionSlider *>(option);
        if (slider && slider->orientation == Qt::Horizontal) {
            const QRect groove = subControlRect(CC_Slider, option, SC_SliderGroove, widget);
            const QRect handle = subControlRect(CC_Slider, option, SC_SliderHandle, widget);
            const int trackHeight = Metrics::Settings::SETTINGS_SLIDER_TRACK_HEIGHT;
            const QRect track(groove.left(), groove.center().y() - trackHeight / 2, groove.width(), trackHeight);
            const int activeRight = qBound(track.left(), handle.center().x(), track.right());
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setPen(Qt::NoPen);
            painter->setBrush(colors.panelBorder);
            const qreal trackRadius = trackHeight * Metrics::Settings::SETTINGS_SLIDER_TRACK_RADIUS_RATIO;
            painter->drawRoundedRect(track, trackRadius, trackRadius);
            painter->setBrush(option->state & State_Enabled ? colors.accent : colors.disabledSurface);
            painter->drawRoundedRect(QRect(track.left(), track.top(), qMax(trackHeight, activeRight - track.left()), track.height()), trackRadius, trackRadius);
            painter->setBrush(option->state & State_Enabled ? colors.primaryText : colors.disabledText);
            painter->drawEllipse(handle.center(), Metrics::Settings::SETTINGS_SLIDER_DOT_RADIUS, Metrics::Settings::SETTINGS_SLIDER_DOT_RADIUS);
            painter->restore();
            return;
        }
    }
    const auto *tool = qstyleoption_cast<const QStyleOptionToolButton *>(option);
    if (control != CC_ToolButton || !tool) {
        QCommonStyle::drawComplexControl(control, option, painter, widget);
        return;
    }

    drawToolButton(tool, painter, widget);
}

void UI::AppStyle::drawScrollBar(const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    const auto *scrollBar = qstyleoption_cast<const QStyleOptionSlider *>(option);
    if (!scrollBar || scrollBar->orientation != Qt::Vertical) {
        QCommonStyle::drawComplexControl(CC_ScrollBar, option, painter, widget);
        return;
    }
    const QRect handle = subControlRect(CC_ScrollBar, option, SC_ScrollBarSlider, widget);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setPen(Qt::NoPen);
    painter->setBrush(widget->property("uiConsoleScrollBar").toBool() ? colors.mainWidgetBackground : colors.panelBackground);
    painter->drawRect(scrollBar->rect);
    const int trackLeft = scrollBar->rect.left() +
                          (scrollBar->rect.width() - Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH) / Metrics::Geometry::VERTICAL_CENTER_DIVISOR;
    const QRect track(trackLeft, scrollBar->rect.top(), Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_TRACK_WIDTH, scrollBar->rect.height());
    painter->setPen(colors.panelSeparator);
    painter->setBrush(colors.tabInactiveBackground);
    painter->drawRoundedRect(
        QRectF(track).adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL),
        Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_RADIUS, Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_RADIUS);
    painter->setPen(colors.panelSeparator);
    painter->setBrush(widget->property("uiConsoleScrollBar").toBool() ? colors.secondaryText : DOCUMENT_SCROLLBAR_THUMB_COLOR);
    painter->drawRoundedRect(handle, Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_RADIUS, Metrics::StartPage::DOCUMENT_LIST_SCROLLBAR_RADIUS);
    painter->restore();
}

void UI::AppStyle::drawInputArrows(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    const bool enabled = option->state & State_Enabled;
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const bool focused = option->state & (State_HasFocus | State_MouseOver);
    painter->setPen(QPen(focused ? colors.accent : colors.panelBorder, Metrics::Settings::SETTINGS_BORDER_STROKE_WIDTH));
    painter->setBrush(colors.panelBackground);
    painter->drawRoundedRect(QRectF(option->rect)
                                 .adjusted(Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL, Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL,
                                           -Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL, -Metrics::Settings::SETTINGS_BORDER_HALF_PIXEL),
                             Metrics::Settings::SETTINGS_BUTTON_RADIUS, Metrics::Settings::SETTINGS_BUTTON_RADIUS);
    painter->setPen(
        QPen(enabled ? colors.primaryText : colors.disabledText, Metrics::Settings::COMBO_BORDER_STROKE_WIDTH, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    const auto arrow = [painter](const QPointF center, const qreal direction) {
        QPainterPath path;
        path.moveTo(center + QPointF(-Metrics::Settings::COMBO_ARROW_HALF_WIDTH, -Metrics::Settings::COMBO_ARROW_HALF_HEIGHT * direction));
        path.lineTo(center + QPointF(Metrics::Geometry::ZERO_INSET, Metrics::Settings::COMBO_ARROW_HALF_HEIGHT * direction));
        path.lineTo(center + QPointF(Metrics::Settings::COMBO_ARROW_HALF_WIDTH, -Metrics::Settings::COMBO_ARROW_HALF_HEIGHT * direction));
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
}

void UI::AppStyle::drawToolButton(const QStyleOptionToolButton *tool, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    const auto *button = qobject_cast<const ToolButton *>(widget);
    const bool enabled = tool->state & State_Enabled;
    const bool pressed = tool->state & (State_Sunken | State_On);
    const bool danger = enabled && button && button->buttonName() == ButtonName::CloseWindow && !button->property("uiTabCloseButton").toBool() &&
                        (pressed || tool->state & State_MouseOver);
    const bool createTabButton = button && button->buttonName() == ButtonName::NewDocumentTab;

    if (createTabButton) {
        const QColor &background = pressed ? colors.surfacePressed : tool->state & State_MouseOver ? colors.surfaceSelected : colors.tabAddBackground;
        drawTopRoundedButtonPanel(*painter, tool->rect, background, Metrics::Tabs::DOCUMENT_TAB_TOP_RADIUS);
    } else if (danger) {
        const bool windowButton = button->property("uiSquareButton").toBool();
        const int radius = windowButton ? Metrics::Geometry::ZERO_RADIUS : Metrics::Geometry::BUTTON_RADIUS;
        const QColor &background = pressed ? colors.dangerPressed : colors.danger;
#ifdef Q_OS_LINUX
        // The window trims the outer corner, including the hover and pressed backgrounds.
        if (windowButton) {
            painter->fillRect(tool->rect, background);
        } else
#endif
        {
            drawButtonPanel(*painter, tool->rect, background, radius);
        }
    } else {
        drawPrimitive(PE_PanelButtonTool, tool, painter, widget);
    }
    const auto *style = button ? button->buttonStyle() : nullptr;
    const QColor &foreground = enabled ? (style ? colors.*(style->foreground) : colors.primaryText) : colors.disabledText;
    drawSymbol(*painter, *tool, danger ? colors.highlightedText : foreground, colors, icons_);
    drawTabToolFocus(*painter, *tool, button, colors.accent);
    if (widget && widget->property("uiMenuIndicator").toBool()) {
        drawMenuIndicator(*painter, tool->rect, foreground);
    }
}

void UI::AppStyle::drawButtonBackground(const QStyleOption *option, QPainter *painter, const QWidget *widget) const {
    const auto &colors = *currentPalette_;
    const auto state = option->state;
    const auto *button = qobject_cast<const ToolButton *>(widget);
    const auto *style = button ? button->buttonStyle() : nullptr;
    const QColor *background = &colors.surface;
    if (!(state & State_Enabled)) {
        background = &colors.disabledSurface;
    } else if (state & State_Sunken) {
        background = &colors.surfacePressed;
    } else if (state & State_On) {
        background = &colors.surfaceSelected;
    } else if ((state & (State_MouseOver | State_HasFocus)) && !(widget && widget->property("uiSnapOptionButton").toBool())) {
        background =
            style ? &(colors.*(style->hover)) : (widget && widget->property("uiStrongHighlight").toBool() ? &colors.surfaceSelected : &colors.surfaceHover);
    } else if (state & State_AutoRaise) {
        return;
    }
    const bool squareButton = widget && widget->property("uiSquareButton").toBool();
    const bool compactTopBarHighlight = widget && widget->property("uiActionStyle").toString() == QStringLiteral("compactTopBar");
    const QRect panelRect = compactTopBarHighlight ? option->rect.adjusted(Metrics::Geometry::ONE_PIXEL, Metrics::Geometry::ONE_PIXEL,
                                                                           -Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL)
                                                   : option->rect;
    const int radius = style ? style->radius : Metrics::Geometry::BUTTON_RADIUS;
    drawButtonPanel(*painter, panelRect, *background, squareButton ? Metrics::Geometry::ZERO_RADIUS : radius);
}
