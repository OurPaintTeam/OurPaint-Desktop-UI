#ifndef OURPAINT_UI_RESPONSIVETOOLSTRIP_H
#define OURPAINT_UI_RESPONSIVETOOLSTRIP_H

#include "../Appearance/Metrics.h"

#include <QList>
#include <QPointer>
#include <QSet>
#include <QVector>
#include <QWidget>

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
        QVector<QWidget *> panelItems_;
        QSet<QWidget *> desiredHiddenItems_;
        QPointer<QWidget> overlayWindow_;
        QPointer<ToolOverflowPanel> overflowPanel_;
        ToolButton *overflowButton_{nullptr};
        int stripHeight_{Metrics::ZERO_SIZE};
        int buttonSize_{Metrics::ZERO_SIZE};
        int spacing_{Metrics::TOOLBAR_BUTTON_GAP};
        QVector<int> widthsByHiddenCount_;
        QVector<QWidget *> overflowOrder_;
        bool restoringPanelItems_{false};

        static int itemWidth(const QWidget *item);
        void rebuildWidths();
        int requiredWidth(const QSet<QWidget *>& hiddenItems) const;
        bool separatorVisible(qsizetype itemIndex, const QSet<QWidget *>& hiddenItems) const;
        void updateResponsiveVisibility();
        void layoutMainItems();
        void showOverflowPanel();
        void positionOverflowPanel();
        void restoreOverflowItems();
        void clearOverflowLayout();
    };
}

#endif // OURPAINT_UI_RESPONSIVETOOLSTRIP_H
