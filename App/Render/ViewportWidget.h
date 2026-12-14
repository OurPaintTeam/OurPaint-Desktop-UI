#ifndef OURPAINT_RENDER_VIEWPORTWIDGET_H
#define OURPAINT_RENDER_VIEWPORTWIDGET_H

#include <QColor>
#include <QOpenGLWidget>
#include <QPointF>
#include <QTransform>

class QMouseEvent;
class QPainter;
class QWheelEvent;

namespace Render {
    class ViewportWidget final : public QOpenGLWidget {
        Q_OBJECT

    public:
        explicit ViewportWidget(QWidget *parent = nullptr);

        void setGrid(bool enabled, double step);
        void setRenderColors(QColor background, QColor grid);

    protected:
        void paintGL() override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void wheelEvent(QWheelEvent *event) override;

    private:
        static constexpr double INITIAL_VIEW_HEIGHT = 24.0;
        static constexpr double INITIAL_AZIMUTH_DEGREES = -45.0;
        static constexpr double INITIAL_ELEVATION_DEGREES = 45.0;

        QTransform gridToScreen() const;
        void drawGrid(QPainter& painter, const QTransform& transform) const;

        QColor backgroundColor_{QStringLiteral("#F4F4F6")};
        QColor gridColor_{QStringLiteral("#D0D0D4")};
        double gridStep_{1.0};
        double viewHeight_{INITIAL_VIEW_HEIGHT};
        double azimuth_{INITIAL_AZIMUTH_DEGREES};
        double elevation_{INITIAL_ELEVATION_DEGREES};
        QPointF center_;
        QPointF lastMousePosition_;
        bool gridEnabled_{true};
        bool panning_{false};
        bool orbiting_{false};
    };
}

#endif // OURPAINT_RENDER_VIEWPORTWIDGET_H
