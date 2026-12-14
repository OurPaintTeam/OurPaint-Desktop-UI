#ifndef OURPAINT_UI_BASEFRAMELESSPANEL_H
#define OURPAINT_UI_BASEFRAMELESSPANEL_H

#include "../../Localization/LocalizationTypes.h"

#include <QWidget>

class QEvent;
class QLabel;
class QMouseEvent;
class QVBoxLayout;

namespace UI {
    class BaseFramelessPanel : public QWidget {
        Q_OBJECT

    public:
        explicit BaseFramelessPanel(TextId title, QWidget *parent = nullptr);
        QVBoxLayout *centralLayout() const;
        void setResizeEnabled(bool enabled);
        bool isResizeEnabled() const;

    protected:
        void paintEvent(QPaintEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void leaveEvent(QEvent *event) override;
        bool eventFilter(QObject *watched, QEvent *event) override;

    private:
        Qt::Edges resizeEdgesAt(const QPoint& position) const;
        void updateResizeCursor(const QPoint& position);
        void resizeFromGlobalPosition(const QPoint& position);

        QWidget *titleBar_{nullptr};
        QLabel *titleLabel_{nullptr};
        QVBoxLayout *centralLayout_{nullptr};
        bool resizeEnabled_{true};
        bool resizing_{false};
        bool moving_{false};
        Qt::Edges activeResizeEdges_;
        QPoint initialGlobalPosition_;
        QPoint moveOffset_;
        QRect initialGeometry_;
    };
}

#endif // OURPAINT_UI_BASEFRAMELESSPANEL_H
