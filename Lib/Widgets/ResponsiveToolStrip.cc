#include "ResponsiveToolStrip.h"

#include "../Appearance/AppTheme.h"
#include "../Appearance/Metrics.h"
#include "../Controls/ToolActionButton.h"
#include "../Controls/ToolButton.h"
#include "../Controls/WidgetName.h"
#include "ToolOverflowPanel.h"

#include <QAbstractButton>
#include <QApplication>
#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QPainter>
#include <QPalette>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QShowEvent>
#include <QWidget>

#include <algorithm>
#include <iterator>

namespace {
    namespace Metrics = UI::Metrics;

    class StripDivider final : public QWidget {
    public:
        explicit StripDivider(const int height, QWidget *parent) : QWidget(parent) {
            UI::setWidgetName(*this, UI::WidgetName::ResponsiveToolStripSeparator);
            setFixedSize(Metrics::ONE_PIXEL, qMax(Metrics::ONE_PIXEL, height));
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
}

UI::ResponsiveToolStrip::ResponsiveToolStrip(const int stripHeight, const int buttonSize, QWidget *parent)
    : QWidget(parent), stripHeight_(qMax(Metrics::ONE_PIXEL, stripHeight)), buttonSize_(qMax(Metrics::ONE_PIXEL, buttonSize)) {
    setWidgetName(*this, WidgetName::ResponsiveToolStrip);
    setProperty("uiCaptionPassthrough", true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumSize(Metrics::ZERO_INSET, stripHeight_);
    setMaximumHeight(stripHeight_);

    auto *rootWindow = window();
    overlayWindow_ = rootWindow;
    overflowPanel_ = new ToolOverflowPanel(buttonSize_, rootWindow);
    setWidgetName(*overflowPanel_, WidgetName::ResponsiveToolStripOverflowPanel);
    overflowPanel_->hide();
    connect(overflowPanel_, &ToolOverflowPanel::hidden, this, &ResponsiveToolStrip::restoreOverflowItems);

    overflowButton_ = new ToolButton(ButtonName::OverflowButtons, this);
    overflowButton_->setFixedSize(buttonSize_, buttonSize_);
    overflowButton_->setIconSize(QSize(qMin(Metrics::TOOLS_OVERFLOW_ICON_MAX_SIZE, buttonSize_ - Metrics::TOOLS_OVERFLOW_ICON_INSET), qMin(Metrics::TOOLS_OVERFLOW_ICON_MAX_SIZE,
                                                              buttonSize_ - Metrics::TOOLS_OVERFLOW_ICON_INSET)));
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
    for (const StripItem& existing : items_) {
        if (existing.widget == item) {
            return;
        }
    }

    item->setParent(this);
    const QSize fixedSize = item->minimumSize() == item->maximumSize()
                                ? item->minimumSize()
                                : item->sizeHint().expandedTo(item->minimumSizeHint());
    item->setFixedSize(qMax(Metrics::ONE_PIXEL, fixedSize.width()), qMax(Metrics::ONE_PIXEL, fixedSize.height()));
    item->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    items_.append({item, canOverflow, false, true});

    if (auto *actionButton = qobject_cast<ToolActionButton *>(item)) {
        connect(actionButton, &ToolActionButton::actionActivated, this,
                [this](const SketchAction&) {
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

    widthsByHiddenCount_.clear();
    if (isVisible()) {
        updateResponsiveVisibility();
    }
}

void UI::ResponsiveToolStrip::setItemAvailable(QWidget *widget, const bool available) {
    if (!widget) {
        return;
    }
    auto item = std::find_if(items_.begin(), items_.end(), [widget](const StripItem& entry) {
        return entry.widget == widget && !entry.separator;
    });
    if (item == items_.end() || item->available == available) {
        return;
    }
    if (overflowPanel_ && overflowPanel_->isVisible()) {
        overflowPanel_->hide();
    }
    item->available = available;
    widthsByHiddenCount_.clear();
    if (isVisible()) {
        updateResponsiveVisibility();
    } else {
        widget->setVisible(available);
    }
}

void UI::ResponsiveToolStrip::addSeparator(const int height) {
    auto *separator = new StripDivider(height, this);
    items_.append({separator, false, true, true});
    widthsByHiddenCount_.clear();
    if (isVisible()) {
        updateResponsiveVisibility();
    }
}

QSize UI::ResponsiveToolStrip::minimumSizeHint() const {
    return {0, stripHeight_};
}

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
        if (target && target != overflowButton_ && target != overflowPanel_.data() &&
            !overflowPanel_->isAncestorOf(target)) {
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

void UI::ResponsiveToolStrip::rebuildWidths() {
    overflowOrder_.clear();
    widthsByHiddenCount_.clear();
    QSet<QWidget *> hidden;
    widthsByHiddenCount_.append(requiredWidth(hidden));
    for (auto item = items_.crbegin(); item != items_.crend(); ++item) {
        if (!item->separator && item->available && item->canOverflow) {
            overflowOrder_.append(item->widget);
            hidden.insert(item->widget);
            widthsByHiddenCount_.append(requiredWidth(hidden));
        }
    }
}

bool UI::ResponsiveToolStrip::separatorVisible(const qsizetype itemIndex,
                                               const QSet<QWidget *>& hiddenItems) const {
    bool hasVisibleItemOnLeft = false;
    bool hasVisibleItemOnRight = false;
    for (qsizetype index = 0; index < itemIndex; ++index) {
        const StripItem& item = items_.at(index);
        if (!item.separator && item.available && !hiddenItems.contains(item.widget)) {
            hasVisibleItemOnLeft = true;
            break;
        }
    }
    for (qsizetype index = itemIndex + 1; index < items_.size(); ++index) {
        const StripItem& item = items_.at(index);
        if (!item.separator && !hiddenItems.contains(item.widget)) {
            hasVisibleItemOnRight = true;
            break;
        }
    }
    return hasVisibleItemOnLeft && hasVisibleItemOnRight;
}

int UI::ResponsiveToolStrip::requiredWidth(const QSet<QWidget *>& hiddenItems) const {
    int totalWidth = Metrics::ZERO_SIZE;
    int visibleItemCount = 0;
    for (qsizetype index = 0; index < items_.size(); ++index) {
        const StripItem& item = items_.at(index);
        const bool visible = item.available &&
                             (item.separator ? separatorVisible(index, hiddenItems)
                                             : !hiddenItems.contains(item.widget));
        if (!visible) {
            continue;
        }
        totalWidth += itemWidth(item.widget);
        ++visibleItemCount;
    }
    if (visibleItemCount > 1) {
        totalWidth += spacing_ * (visibleItemCount - 1);
    }
    if (!hiddenItems.isEmpty()) {
        if (visibleItemCount > 0) {
            totalWidth += spacing_;
        }
        totalWidth += overflowButton_->width();
    }
    return totalWidth;
}

void UI::ResponsiveToolStrip::updateResponsiveVisibility() {
    const bool rebuild = widthsByHiddenCount_.isEmpty();
    if (rebuild) {
        rebuildWidths();
    }
    qsizetype hiddenCount = 0;
    while (hiddenCount < overflowOrder_.size() && widthsByHiddenCount_.at(hiddenCount) > width()) {
        ++hiddenCount;
    }
    const bool hiddenItemsChanged = rebuild || hiddenCount != desiredHiddenItems_.size();
    if (!hiddenItemsChanged && isVisible()) {
        if (overflowPanel_ && overflowPanel_->isVisible()) {
            positionOverflowPanel();
        }
        return;
    }
    desiredHiddenItems_.clear();
    for (qsizetype index = 0; index < hiddenCount; ++index) {
        desiredHiddenItems_.insert(overflowOrder_.at(index));
    }
    if (hiddenItemsChanged && overflowPanel_ && overflowPanel_->isVisible()) {
        overflowPanel_->hide();
    }

    for (qsizetype index = 0; index < items_.size(); ++index) {
        const StripItem& item = items_.at(index);
        if (!item.widget || item.widget->parentWidget() != this) {
            continue;
        }
        const bool hidden = !item.available ||
                            (item.separator ? !separatorVisible(index, desiredHiddenItems_)
                                            : desiredHiddenItems_.contains(item.widget));
        item.widget->setVisible(!hidden);
    }

    layoutMainItems();
    if (overflowPanel_ && overflowPanel_->isVisible()) {
        positionOverflowPanel();
    }
}

void UI::ResponsiveToolStrip::layoutMainItems() {
    int x = 0;
    int visibleCount = 0;
    const int centerY = qMax(Metrics::ZERO_INSET, (height() - buttonSize_) / 2);

    for (qsizetype index = 0; index < items_.size(); ++index) {
        const StripItem& item = items_.at(index);
        QWidget *widget = item.widget;
        if (!widget || widget->parentWidget() != this || widget->isHidden()) {
            continue;
        }
        if (visibleCount > 0) {
            x += spacing_;
        }
        const int widgetHeight = widget->height();
        widget->setGeometry(x, qMax(Metrics::ZERO_INSET, (height() - widgetHeight) / Metrics::VERTICAL_CENTER_DIVISOR), itemWidth(widget), widgetHeight);
        x += itemWidth(widget);
        ++visibleCount;
    }

    const bool showOverflow = !desiredHiddenItems_.isEmpty();
    overflowButton_->setVisible(showOverflow);
    if (showOverflow) {
        if (visibleCount > 0) {
            x += spacing_;
        }
        overflowButton_->setGeometry(x, centerY, buttonSize_, buttonSize_);
    }
}

void UI::ResponsiveToolStrip::showOverflowPanel() {
    if (desiredHiddenItems_.isEmpty() || !overflowPanel_) {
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

    clearOverflowLayout();
    int previousGroup = -1;
    int groupIndex = 0;
    for (const StripItem& item : items_) {
        if (item.separator) {
            ++groupIndex;
            continue;
        }
        if (!desiredHiddenItems_.contains(item.widget)) {
            continue;
        }
        if (previousGroup >= 0 && previousGroup != groupIndex) {
            auto *separator = new StripDivider(buttonSize_ - Metrics::TWO_PIXELS,
                                                  overflowPanel_->contentWidget());
            panelSeparators_.append(separator);
            overflowPanel_->contentLayout()->addWidget(separator, 0, Qt::AlignVCenter);
        }
        previousGroup = groupIndex;

        item.widget->hide();
        item.widget->setParent(overflowPanel_->contentWidget());
        overflowPanel_->contentLayout()->addWidget(item.widget, 0, Qt::AlignVCenter);
        item.widget->show();
        panelItems_.append(item.widget);
    }

    int contentWidth = Metrics::ZERO_SIZE;
    int contentItemCount = 0;
    for (int index = 0; index < overflowPanel_->contentLayout()->count(); ++index) {
        QWidget *widget = overflowPanel_->contentLayout()->itemAt(index)->widget();
        if (!widget) {
            continue;
        }
        contentWidth += itemWidth(widget);
        ++contentItemCount;
    }
    if (contentItemCount > 1) {
        contentWidth += spacing_ * (contentItemCount - 1);
    }
    overflowPanel_->setContentWidth(qMax(Metrics::ONE_PIXEL, contentWidth));
    positionOverflowPanel();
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

    const int frameInsets = Metrics::RESPONSIVE_PANEL_FRAME_INSET;
    const int maxPanelWidth = qMax(Metrics::ONE_PIXEL, rootWindow->width() - frameInsets);
    const int viewportWidth = qMin(overflowPanel_->contentWidget()->width(),
                                   qMax(Metrics::ONE_PIXEL, maxPanelWidth - frameInsets));
    overflowPanel_->setViewportWidth(viewportWidth);

    const QPoint anchor = overflowButton_->mapTo(rootWindow, QPoint(Metrics::ZERO_INSET, overflowButton_->height()));
    const QSize panelSize = overflowPanel_->size();
    int x = anchor.x();
    int y = anchor.y();
    if (x + panelSize.width() > rootWindow->width()) {
        x = rootWindow->width() - panelSize.width();
    }
    if (y + panelSize.height() > rootWindow->height()) {
        y = overflowButton_->mapTo(rootWindow, QPoint(Metrics::ZERO_COORDINATE, Metrics::ZERO_COORDINATE)).y() - panelSize.height();
    }
    x = qBound(Metrics::ZERO_COORDINATE, x,
               qMax(Metrics::ZERO_COORDINATE, rootWindow->width() - panelSize.width()));
    y = qBound(Metrics::ZERO_COORDINATE, y,
               qMax(Metrics::ZERO_COORDINATE, rootWindow->height() - panelSize.height()));
    overflowPanel_->move(rootWindow->mapToGlobal(QPoint(x, y)));
}

void UI::ResponsiveToolStrip::restoreOverflowItems() {
    if (restoringPanelItems_) {
        return;
    }
    restoringPanelItems_ = true;
    qApp->removeEventFilter(this);
    clearOverflowLayout();
    const QVector<QWidget *> restoredItems = panelItems_;
    panelItems_.clear();
    for (QWidget *item : restoredItems) {
        if (!item) {
            continue;
        }
        item->hide();
        item->setParent(this);
        item->setVisible(!desiredHiddenItems_.contains(item));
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
