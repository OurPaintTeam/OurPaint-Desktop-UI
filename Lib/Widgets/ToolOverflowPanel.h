#ifndef OURPAINT_UI_WIDGETS_TOOLOVERFLOWPANEL_H
#define OURPAINT_UI_WIDGETS_TOOLOVERFLOWPANEL_H

#include "../Appearance/Metrics.h"

#include <QWidget>

class QHBoxLayout;
class QEvent;
class QHideEvent;
class QScrollArea;

namespace UI {
    class ToolOverflowPanel final : public QWidget {
        Q_OBJECT

    public:
        explicit ToolOverflowPanel(int buttonSize, QWidget *parent = nullptr);

        QHBoxLayout *contentLayout() const;
        QWidget *contentWidget() const;
        void setContentWidth(int width);
        void setViewportWidth(int width);

    signals:
        void hidden();

    protected:
        void paintEvent(QPaintEvent *event) override;
        void changeEvent(QEvent *event) override;
        void hideEvent(QHideEvent *event) override;

    private:
        void updateSurfaceBackground();

        QScrollArea *scrollArea_{nullptr};
        QWidget *contentWidget_{nullptr};
        QHBoxLayout *contentLayout_{nullptr};
        int buttonSize_{Metrics::ZERO_SIZE};
    };
}

#endif // OURPAINT_UI_WIDGETS_TOOLOVERFLOWPANEL_H
