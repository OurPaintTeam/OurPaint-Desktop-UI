#ifndef OURPAINT_UI_RESPONSIVETOOLSTRIPLAYOUT_H
#define OURPAINT_UI_RESPONSIVETOOLSTRIPLAYOUT_H

#include <QBitArray>
#include <QVector>

namespace UI::Detail {
struct ToolStripLayoutItem {
    int width;
    bool canOverflow;
    bool separator;
    bool available;
};

struct ToolStripOverflowItem {
    qsizetype index;
    bool separatorBefore;

    bool operator==(const ToolStripOverflowItem&) const = default;
};

struct ToolStripLayoutPlan {
    QBitArray mainVisibility;
    QVector<ToolStripOverflowItem> overflowItems;

    bool operator==(const ToolStripLayoutPlan&) const = default;
    int overflowContentWidth(const QVector<int>& itemWidths, int spacing, int separatorWidth) const;
};

// Plans use item indices and logical widths only. They never hold or move widgets.
class ResponsiveToolStripLayout final {
public:
    ResponsiveToolStripLayout(QVector<ToolStripLayoutItem> items, int spacing, int overflowButtonWidth);

    qsizetype overflowCountForWidth(int availableWidth) const;
    ToolStripLayoutPlan planForOverflowCount(qsizetype overflowCount) const;

private:
    QVector<ToolStripLayoutItem> items_;
    QVector<qsizetype> overflowOrder_;
    QVector<qint64> widthsByOverflowCount_;
};
}  // namespace UI::Detail

#endif  // OURPAINT_UI_RESPONSIVETOOLSTRIPLAYOUT_H
