#include "ResponsiveToolStrip.h"

#include <QAbstractButton>
#include <QApplication>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QResizeEvent>
#include <QScopedValueRollback>
#include <QShowEvent>
#include <QWidget>
#include <algorithm>
#include <utility>

#include "../Appearance/AppTheme.h"
#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/ToolMetrics.h"
#include "../Controls/ToolActionButton.h"
#include "../Controls/ToolButton.h"
#include "../Controls/WidgetName.h"
#include "ToolOverflowPanel.h"

namespace {
namespace Metrics = UI::Metrics;

class StripDivider final : public QWidget {
public:
    explicit StripDivider(const int height, QWidget *parent) : QWidget(parent) {
        UI::setWidgetName(*this, UI::WidgetName::ResponsiveToolStripSeparator);
        setFixedSize(Metrics::Geometry::ONE_PIXEL, qMax(Metrics::Geometry::ONE_PIXEL, height));
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        QWidget::paintEvent(event);
        QPainter painter(this);
        painter.fillRect(rect(), UI::AppTheme::currentPalette().primaryText);
    }
};

void clearLayout(QLayout *layout) {
    while (QLayoutItem *item = layout->takeAt(0)) {
        delete item;
    }
}
}  // namespace

UI::ResponsiveToolStrip::ResponsiveToolStrip(const int stripHeight, const int buttonSize, QWidget *parent)
    : QWidget(parent), stripHeight_(qMax(Metrics::Geometry::ONE_PIXEL, stripHeight)), buttonSize_(qMax(Metrics::Geometry::ONE_PIXEL, buttonSize)) {
    setWidgetName(*this, WidgetName::ResponsiveToolStrip);
    setProperty("uiCaptionPassthrough", true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumSize(Metrics::Geometry::ZERO_INSET, stripHeight_);
    setMaximumHeight(stripHeight_);

    auto *rootWindow = window();
    overlayWindow_ = rootWindow;
    overflowPanel_ = new ToolOverflowPanel(buttonSize_, rootWindow);
    setWidgetName(*overflowPanel_, WidgetName::ResponsiveToolStripOverflowPanel);
    overflowPanel_->hide();
    connect(overflowPanel_, &ToolOverflowPanel::hidden, this, &ResponsiveToolStrip::restoreOverflowItems);

    overflowButton_ = new ToolButton(ButtonName::OverflowButtons, this);
    overflowButton_->setFixedSize(buttonSize_, buttonSize_);
    overflowButton_->setIconSize(QSize(qMin(Metrics::Tools::TOOLS_OVERFLOW_ICON_MAX_SIZE, buttonSize_ - Metrics::Tools::TOOLS_OVERFLOW_ICON_INSET),
                                       qMin(Metrics::Tools::TOOLS_OVERFLOW_ICON_MAX_SIZE, buttonSize_ - Metrics::Tools::TOOLS_OVERFLOW_ICON_INSET)));
    overflowButton_->setFocusPolicy(Qt::NoFocus);
    overflowButton_->setToolButtonStyle(Qt::ToolButtonIconOnly);
    overflowButton_->hide();
    connect(overflowButton_, &QAbstractButton::clicked, this, [this]() {
        if (!overflowPanel_) {
            return;
        }
        if (overflowPanel_->isVisible()) {
            overflowPanel_->hide();
        } else {
            showOverflowPanel();
        }
    });
}

UI::ResponsiveToolStrip::~ResponsiveToolStrip() {
    if (qApp) {
        qApp->removeEventFilter(this);
    }
    if (overflowPanel_) {
        overflowPanel_->disconnect(this);
        delete overflowPanel_.data();
        overflowPanel_ = nullptr;
    }
}

void UI::ResponsiveToolStrip::addItem(QWidget *item, const bool canOverflow) {
    if (!item) {
        return;
    }
    for (const StripItem &existing : items_) {
        if (existing.widget == item) {
            return;
        }
    }

    item->setParent(this);
    const QSize fixedSize = item->minimumSize() == item->maximumSize() ? item->minimumSize() : item->sizeHint().expandedTo(item->minimumSizeHint());
    item->setFixedSize(qMax(Metrics::Geometry::ONE_PIXEL, fixedSize.width()), qMax(Metrics::Geometry::ONE_PIXEL, fixedSize.height()));
    item->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    items_.append({item, canOverflow, false, true});

    if (auto *actionButton = qobject_cast<ToolActionButton *>(item)) {
        connect(actionButton, &ToolActionButton::actionActivated, this, [this](const SketchAction &) {
            if (overflowPanel_ && overflowPanel_->isVisible()) {
                overflowPanel_->hide();
            }
        });
    }
    if (auto *button = qobject_cast<QAbstractButton *>(item)) {
        connect(button, &QAbstractButton::clicked, this, [this]() {
            if (overflowPanel_ && overflowPanel_->isVisible()) {
                overflowPanel_->hide();
            }
        });
    }

    layout_.reset();
    if (isVisible()) {
        updateResponsiveVisibility();
    }
}

void UI::ResponsiveToolStrip::setItemAvailable(QWidget *widget, const bool available) { setItemsAvailable({{widget, available}}); }

void UI::ResponsiveToolStrip::setItemsAvailable(const QHash<QWidget *, bool> &changes) {
    if (changes.isEmpty()) {
        return;
    }
    bool changed = false;
    for (auto &item : items_) {
        const auto it = changes.constFind(item.widget);
        if (!item.widget || item.separator || it == changes.cend() || item.available == it.value()) {
            continue;
        }
        item.available = it.value();
        changed = true;
        if (!isVisible()) {
            item.widget->setVisible(item.available);
        }
    }
    if (!changed) {
        return;
    }
    layout_.reset();
    if (overflowPanel_ && overflowPanel_->isVisible()) {
        overflowPanel_->hide();
    }
    if (isVisible()) {
        updateResponsiveVisibility();
    }
}

void UI::ResponsiveToolStrip::addSeparator(const int height) {
    auto *separator = new StripDivider(height, this);
    items_.append({separator, false, true, true});
    layout_.reset();
    if (isVisible()) {
        updateResponsiveVisibility();
    }
}

QSize UI::ResponsiveToolStrip::minimumSizeHint() const { return {0, stripHeight_}; }

void UI::ResponsiveToolStrip::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateResponsiveVisibility();
}

void UI::ResponsiveToolStrip::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    updateResponsiveVisibility();
}

void UI::ResponsiveToolStrip::hideEvent(QHideEvent *event) {
    if (overflowPanel_ && overflowPanel_->isVisible()) {
        overflowPanel_->hide();
    }
    QWidget::hideEvent(event);
}

bool UI::ResponsiveToolStrip::eventFilter(QObject *watched, QEvent *event) {
    if (!overflowPanel_ || !overflowPanel_->isVisible()) {
        return QWidget::eventFilter(watched, event);
    }

    if (event->type() == QEvent::MouseButtonPress) {
        auto *target = qobject_cast<QWidget *>(watched);
        if (target && target != overflowButton_ && target != overflowPanel_.data() && !overflowPanel_->isAncestorOf(target)) {
            overflowPanel_->hide();
        }
    } else if (watched == overlayWindow_.data()) {
        if (event->type() == QEvent::Hide || event->type() == QEvent::WindowDeactivate) {
            overflowPanel_->hide();
        } else if (event->type() == QEvent::Move || event->type() == QEvent::Resize) {
            positionOverflowPanel();
        }
    }
    return QWidget::eventFilter(watched, event);
}

int UI::ResponsiveToolStrip::itemWidth(const QWidget *item) {
    if (!item) {
        return 0;
    }
    if (item->minimumWidth() == item->maximumWidth()) {
        return item->minimumWidth();
    }
    return qMax(item->minimumSizeHint().width(), item->sizeHint().width());
}

void UI::ResponsiveToolStrip::rebuildLayout() {
    QVector<Detail::ToolStripLayoutItem> items;
    items.reserve(items_.size());
    for (const StripItem &item : items_) {
        items.append({itemWidth(item.widget), item.canOverflow, item.separator, item.available});
    }
    layout_.emplace(std::move(items), spacing_, overflowButton_->width());
}

void UI::ResponsiveToolStrip::updateResponsiveVisibility() {
    const bool rebuild = !layout_;
    if (rebuild) {
        rebuildLayout();
    }
    const qsizetype overflowCount = layout_->overflowCountForWidth(width());
    const bool overflowChanged = rebuild || overflowCount != layoutPlan_.overflowItems.size();
    if (!overflowChanged && isVisible()) {
        if (overflowPanel_ && overflowPanel_->isVisible()) {
            positionOverflowPanel();
        }
        return;
    }
    layoutPlan_ = layout_->planForOverflowCount(overflowCount);
    if (overflowChanged && overflowPanel_ && overflowPanel_->isVisible()) {
        overflowPanel_->hide();
    }

    for (qsizetype index = 0; index < items_.size(); ++index) {
        QWidget *widget = items_.at(index).widget;
        if (widget && widget->parentWidget() == this) {
            widget->setVisible(layoutPlan_.mainVisibility.testBit(index));
        }
    }

    layoutMainItems();
    if (overflowPanel_ && overflowPanel_->isVisible()) {
        positionOverflowPanel();
    }
}

void UI::ResponsiveToolStrip::layoutMainItems() {
    int x = 0;
    int visibleCount = 0;
    const int centerY = qMax(Metrics::Geometry::ZERO_INSET, (height() - buttonSize_) / 2);

    for (qsizetype index = 0; index < items_.size(); ++index) {
        const StripItem &item = items_.at(index);
        QWidget *widget = item.widget;
        if (!widget || widget->parentWidget() != this || widget->isHidden()) {
            continue;
        }
        if (visibleCount > 0) {
            x += spacing_;
        }
        const int widgetHeight = widget->height();
        const QRect bounds(x, qMax(Metrics::Geometry::ZERO_INSET, (height() - widgetHeight) / Metrics::Geometry::VERTICAL_CENTER_DIVISOR), itemWidth(widget),
                           widgetHeight);
        if (widget->geometry() != bounds) {
            widget->setGeometry(bounds);
        }
        x += bounds.width();
        ++visibleCount;
    }

    const bool showOverflow = !layoutPlan_.overflowItems.isEmpty();
    overflowButton_->setVisible(showOverflow);
    if (showOverflow) {
        if (visibleCount > 0) {
            x += spacing_;
        }
        const QRect bounds(x, centerY, buttonSize_, buttonSize_);
        if (overflowButton_->geometry() != bounds) {
            overflowButton_->setGeometry(bounds);
        }
    }
}

void UI::ResponsiveToolStrip::showOverflowPanel() {
    if (openingOverflowPanel_ || restoringPanelItems_ || layoutPlan_.overflowItems.isEmpty() || !overflowPanel_) {
        return;
    }

    QWidget *rootWindow = window();
    if (!rootWindow) {
        return;
    }
    const QScopedValueRollback opening(openingOverflowPanel_, true);
    // Reparenting delivers widget events synchronously, which can recalculate the layout.
    const auto plan = layoutPlan_;
    if (overflowPanel_->parentWidget() != rootWindow) {
        overflowPanel_->setParent(rootWindow);
    }
    overlayWindow_ = rootWindow;

    clearOverflowLayout();
    for (const auto &entry : plan.overflowItems) {
        if (entry.separatorBefore) {
            auto *separator = new StripDivider(buttonSize_ - Metrics::Geometry::TWO_PIXELS, overflowPanel_->contentWidget());
            panelSeparators_.append(separator);
            overflowPanel_->contentLayout()->addWidget(separator, 0, Qt::AlignVCenter);
        }

        QWidget *widget = items_.at(entry.index).widget;
        widget->hide();
        widget->setParent(overflowPanel_->contentWidget());
        overflowPanel_->contentLayout()->addWidget(widget, 0, Qt::AlignVCenter);
        widget->show();
        panelItemIndexes_.append(entry.index);
    }

    // Measure the live controls once they are in the popup, as in the main strip.
    QVector<int> popupItemWidths;
    popupItemWidths.reserve(plan.overflowItems.size());
    for (const auto &entry : plan.overflowItems) {
        popupItemWidths.append(itemWidth(items_.at(entry.index).widget));
    }
    const int contentWidth = plan.overflowContentWidth(popupItemWidths, spacing_, Metrics::Geometry::ONE_PIXEL);
    overflowPanel_->setContentWidth(qMax(Metrics::Geometry::ONE_PIXEL, contentWidth));
    positionOverflowPanel();
    if (plan != layoutPlan_ || !isVisible()) {
        restoreOverflowItems();
        return;
    }
    qApp->installEventFilter(this);
    overflowPanel_->show();
    overflowPanel_->raise();
}

void UI::ResponsiveToolStrip::positionOverflowPanel() {
    if (!overflowPanel_ || !overflowButton_) {
        return;
    }
    QWidget *rootWindow = window();
    if (!rootWindow) {
        return;
    }
    if (overflowPanel_->parentWidget() != rootWindow) {
        overflowPanel_->setParent(rootWindow);
    }
    overlayWindow_ = rootWindow;

    const int frameInsets = Metrics::Tools::RESPONSIVE_PANEL_FRAME_INSET;
    const int maxPanelWidth = qMax(Metrics::Geometry::ONE_PIXEL, rootWindow->width() - frameInsets);
    const int viewportWidth = qMin(overflowPanel_->contentWidget()->width(), qMax(Metrics::Geometry::ONE_PIXEL, maxPanelWidth - frameInsets));
    overflowPanel_->setViewportWidth(viewportWidth);

    const QPoint anchor = overflowButton_->mapTo(rootWindow, QPoint(Metrics::Geometry::ZERO_INSET, overflowButton_->height()));
    const QSize panelSize = overflowPanel_->size();
    int x = anchor.x();
    int y = anchor.y();
    if (x + panelSize.width() > rootWindow->width()) {
        x = rootWindow->width() - panelSize.width();
    }
    if (y + panelSize.height() > rootWindow->height()) {
        y = overflowButton_->mapTo(rootWindow, QPoint(Metrics::Geometry::ZERO_COORDINATE, Metrics::Geometry::ZERO_COORDINATE)).y() - panelSize.height();
    }
    x = qBound(Metrics::Geometry::ZERO_COORDINATE, x, qMax(Metrics::Geometry::ZERO_COORDINATE, rootWindow->width() - panelSize.width()));
    y = qBound(Metrics::Geometry::ZERO_COORDINATE, y, qMax(Metrics::Geometry::ZERO_COORDINATE, rootWindow->height() - panelSize.height()));
    overflowPanel_->move(rootWindow->mapToGlobal(QPoint(x, y)));
}

void UI::ResponsiveToolStrip::restoreOverflowItems() {
    if (restoringPanelItems_) {
        return;
    }
    restoringPanelItems_ = true;
    qApp->removeEventFilter(this);
    clearOverflowLayout();
    const QVector<qsizetype> restoredIndexes = std::exchange(panelItemIndexes_, {});
    for (const qsizetype index : restoredIndexes) {
        QWidget *item = items_.at(index).widget;
        if (!item) {
            continue;
        }
        item->hide();
        item->setParent(this);
        item->setVisible(layoutPlan_.mainVisibility.testBit(index));
    }
    restoringPanelItems_ = false;
    layoutMainItems();
}

void UI::ResponsiveToolStrip::clearOverflowLayout() {
    if (overflowPanel_) {
        clearLayout(overflowPanel_->contentLayout());
    }
    qDeleteAll(panelSeparators_);
    panelSeparators_.clear();
}
