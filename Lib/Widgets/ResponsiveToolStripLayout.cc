#include "ResponsiveToolStripLayout.h"

#include <algorithm>
#include <functional>
#include <utility>

namespace {
struct Neighbours {
    qsizetype previous{-1};
    qsizetype next{-1};
    qsizetype separator{-1};
};
}  // namespace

UI::Detail::ResponsiveToolStripLayout::ResponsiveToolStripLayout(QVector<ToolStripLayoutItem> items, const int spacing, const int overflowButtonWidth)
    : items_(std::move(items)) {
    // Include a trailing gap in every contribution. Only the full strip lacks a final button.
    QVector<Neighbours> links(items_.size());
    const auto dividerCost = [&](qsizetype left, qsizetype right) -> qint64 {
        if (left < 0 || right < 0) {
            return 0;
        }
        const auto divider = links.at(right).separator;
        return divider > left ? qint64(items_.at(divider).width) + spacing : 0;
    };
    qint64 width = 0;
    qsizetype last = -1;
    qsizetype separator = -1;
    for (qsizetype i = 0; i < items_.size(); ++i) {
        const auto& item = items_.at(i);
        if (!item.available) {
            continue;
        }
        if (item.separator) {
            separator = i;
            continue;
        }
        links[i].previous = last;
        links[i].separator = separator;
        if (last >= 0) {
            links[last].next = i;
        }
        width += qint64(item.width) + spacing + dividerCost(last, i);
        last = i;
        if (item.canOverflow) {
            overflowOrder_.append(i);
        }
    }
    std::reverse(overflowOrder_.begin(), overflowOrder_.end());
    widthsByOverflowCount_.reserve(overflowOrder_.size() + 1);
    widthsByOverflowCount_.append(last < 0 ? 0 : width - spacing);
    // Removing an item affects only its two adjacent gaps, even between pinned items.
    for (const auto i : std::as_const(overflowOrder_)) {
        const auto left = links.at(i).previous;
        const auto right = links.at(i).next;
        width -= qint64(items_.at(i).width) + spacing + dividerCost(left, i) + dividerCost(i, right);
        width += dividerCost(left, right);
        if (left >= 0) {
            links[left].next = right;
        }
        if (right >= 0) {
            links[right].previous = left;
        }
        widthsByOverflowCount_.append(width + overflowButtonWidth);
    }
}

qsizetype UI::Detail::ResponsiveToolStripLayout::overflowCountForWidth(const int availableWidth) const {
    // The first overflow can increase width. Only the remaining thresholds are monotone.
    if (widthsByOverflowCount_.first() <= availableWidth) {
        return 0;
    }
    const auto first = widthsByOverflowCount_.cbegin();
    const auto fit = std::lower_bound(first + 1, widthsByOverflowCount_.cend(), availableWidth, std::greater<qint64>());
    return qMin<qsizetype>(fit - first, overflowOrder_.size());
}

UI::Detail::ToolStripLayoutPlan UI::Detail::ResponsiveToolStripLayout::planForOverflowCount(const qsizetype overflowCount) const {
    Q_ASSERT(overflowCount >= 0 && overflowCount <= overflowOrder_.size());
    QBitArray overflowed(items_.size());
    for (qsizetype index = 0; index < overflowCount; ++index) {
        overflowed.setBit(overflowOrder_.at(index));
    }

    ToolStripLayoutPlan plan;
    plan.mainVisibility.resize(items_.size());
    bool hasMain = false;
    qsizetype divider = -1;
    bool separatorPending = false;
    for (qsizetype index = 0; index < items_.size(); ++index) {
        const auto& item = items_.at(index);
        if (!item.available) {
            continue;
        }
        if (item.separator) {
            divider = index;
            separatorPending = !plan.overflowItems.isEmpty();
        } else if (overflowed.testBit(index)) {
            plan.overflowItems.append({index, separatorPending});
            separatorPending = false;
        } else {
            if (hasMain && divider >= 0) {
                plan.mainVisibility.setBit(divider);
            }
            plan.mainVisibility.setBit(index);
            hasMain = true;
            divider = -1;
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
