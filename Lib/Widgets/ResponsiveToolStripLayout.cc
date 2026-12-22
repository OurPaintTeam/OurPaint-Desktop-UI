#include "ResponsiveToolStripLayout.h"

#include <utility>

UI::Detail::ResponsiveToolStripLayout::ResponsiveToolStripLayout(QVector<ToolStripLayoutItem> items, const int spacing, const int overflowButtonWidth)
    : items_(std::move(items)), spacing_(spacing), overflowButtonWidth_(overflowButtonWidth) {
    QBitArray overflowed(items_.size());
    widthsByOverflowCount_.append(requiredWidth(mainVisibility(overflowed), false));
    for (qsizetype index = items_.size(); index-- > 0;) {
        const auto& item = items_.at(index);
        if (!item.separator && item.available && item.canOverflow) {
            overflowOrder_.append(index);
            overflowed.setBit(index);
            widthsByOverflowCount_.append(requiredWidth(mainVisibility(overflowed), true));
        }
    }
}

qsizetype UI::Detail::ResponsiveToolStripLayout::overflowCountForWidth(const int availableWidth) const {
    // Overflow can initially make the strip wider if the overflow button is wider than the first hidden item.
    qsizetype count = 0;
    while (count < overflowOrder_.size() && widthsByOverflowCount_.at(count) > availableWidth) {
        ++count;
    }
    return count;
}

UI::Detail::ToolStripLayoutPlan UI::Detail::ResponsiveToolStripLayout::planForOverflowCount(const qsizetype overflowCount) const {
    QBitArray overflowed(items_.size());
    for (qsizetype index = 0; index < overflowCount; ++index) {
        overflowed.setBit(overflowOrder_.at(index));
    }

    ToolStripLayoutPlan plan;
    plan.mainVisibility = mainVisibility(overflowed);
    bool separatorPending = false;
    for (qsizetype index = 0; index < items_.size(); ++index) {
        const auto& item = items_.at(index);
        if (item.separator) {
            separatorPending = !plan.overflowItems.isEmpty();
        } else if (overflowed.testBit(index)) {
            plan.overflowItems.append({index, separatorPending});
            separatorPending = false;
        }
    }
    return plan;
}

int UI::Detail::ToolStripLayoutPlan::overflowContentWidth(const QVector<int>& itemWidths, const int spacing, const int separatorWidth) const {
    Q_ASSERT(itemWidths.size() == overflowItems.size());
    int width = 0;
    qsizetype itemCount = itemWidths.size();
    for (qsizetype index = 0; index < itemWidths.size(); ++index) {
        width += itemWidths.at(index);
        if (overflowItems.at(index).separatorBefore) {
            width += separatorWidth;
            ++itemCount;
        }
    }
    if (itemCount > 1) {
        width += spacing * (itemCount - 1);
    }
    return width;
}

QBitArray UI::Detail::ResponsiveToolStripLayout::mainVisibility(const QBitArray& overflowed) const {
    QBitArray visible(items_.size());
    bool hasItemOnRight = false;
    for (qsizetype index = items_.size(); index-- > 0;) {
        if (items_.at(index).separator) {
            visible.setBit(index, hasItemOnRight);
        } else if (!overflowed.testBit(index)) {
            // As before, an unavailable item counts on the right, but not on the left.
            hasItemOnRight = true;
        }
    }

    bool hasVisibleItemOnLeft = false;
    for (qsizetype index = 0; index < items_.size(); ++index) {
        const auto& item = items_.at(index);
        if (item.separator) {
            visible.setBit(index, item.available && hasVisibleItemOnLeft && visible.testBit(index));
        } else {
            const bool show = item.available && !overflowed.testBit(index);
            visible.setBit(index, show);
            hasVisibleItemOnLeft = hasVisibleItemOnLeft || show;
        }
    }
    return visible;
}

int UI::Detail::ResponsiveToolStripLayout::requiredWidth(const QBitArray& visible, const bool showOverflowButton) const {
    int width = 0;
    int visibleCount = 0;
    for (qsizetype index = 0; index < items_.size(); ++index) {
        if (visible.testBit(index)) {
            width += items_.at(index).width;
            ++visibleCount;
        }
    }
    if (showOverflowButton) {
        width += overflowButtonWidth_;
        ++visibleCount;
    }
    if (visibleCount > 1) {
        width += spacing_ * (visibleCount - 1);
    }
    return width;
}
