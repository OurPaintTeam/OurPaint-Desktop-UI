#ifndef OURPAINT_UI_RESPONSIVETOOLSTRIP_H
#define OURPAINT_UI_RESPONSIVETOOLSTRIP_H

#include <QHash>
#include <QList>
#include <QPointer>
#include <QVector>
#include <QWidget>
#include <optional>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/ToolMetrics.h"
#include "ResponsiveToolStripLayout.h"

class QEvent;
class QResizeEvent;
class QShowEvent;

namespace UI {
class ToolButton;
class ToolOverflowPanel;

class ResponsiveToolStrip final : public QWidget {
public:
    explicit ResponsiveToolStrip(int stripHeight, int buttonSize, QWidget *parent = nullptr);
    ~ResponsiveToolStrip() override;

    void addItem(QWidget *item, bool canOverflow = true);
    void addSeparator(int height);
    void setItemsAvailable(const QHash<QWidget *, bool> &changes);
    void setItemAvailable(QWidget *item, bool available);

protected:
    QSize minimumSizeHint() const override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct StripItem {
        QWidget *widget{nullptr};
        bool canOverflow{true};
        bool separator{false};
        bool available{true};
    };

    QVector<StripItem> items_;
    QVector<QWidget *> panelSeparators_;
    QVector<qsizetype> panelItemIndexes_;
    QPointer<QWidget> overlayWindow_;
    QPointer<ToolOverflowPanel> overflowPanel_;
    ToolButton *overflowButton_{nullptr};
    int stripHeight_{Metrics::Geometry::ZERO_SIZE};
    int buttonSize_{Metrics::Geometry::ZERO_SIZE};
    int spacing_{Metrics::Tools::TOOLBAR_BUTTON_GAP};
    std::optional<Detail::ResponsiveToolStripLayout> layout_;
    Detail::ToolStripLayoutPlan layoutPlan_;
    bool openingOverflowPanel_{false};
    bool restoringPanelItems_{false};

    static int itemWidth(const QWidget *item);
    void rebuildLayout();
    void updateResponsiveVisibility();
    void layoutMainItems();
    void showOverflowPanel();
    void positionOverflowPanel();
    void restoreOverflowItems();
    void clearOverflowLayout();
};
}  // namespace UI

#endif  // OURPAINT_UI_RESPONSIVETOOLSTRIP_H
