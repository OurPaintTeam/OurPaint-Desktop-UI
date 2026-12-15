#ifndef OURPAINT_APP_RENDER_VIEWPORTWINDOW_H
#define OURPAINT_APP_RENDER_VIEWPORTWINDOW_H

#include <QColor>
#include <QPointF>
#include <QTransform>
#include <QWindow>

#include <memory>

namespace AppUI::Render {
    class GridRenderThread;

    class ViewportWindow final : public QWindow {
        Q_OBJECT

    public:
        explicit ViewportWindow(QWindow *parent = nullptr);
        ~ViewportWindow() override;

        void setGrid(bool enabled, double step);
        void setRenderColors(QColor background, QColor grid);

    signals:
        void frameRendered();
        void renderFailed(const QString& message);

    protected:
        bool event(QEvent *event) override;
        void exposeEvent(QExposeEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void wheelEvent(QWheelEvent *event) override;

    private:
        static constexpr double INITIAL_VIEW_HEIGHT = 24.0;
        static constexpr double INITIAL_AZIMUTH_DEGREES = -45.0;
        static constexpr double INITIAL_ELEVATION_DEGREES = 45.0;

        QTransform gridToScreen() const;
        void submitFrame();
        void stopRenderer();

        std::unique_ptr<GridRenderThread> renderer_;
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
        bool renderFailed_{false};
    };
}

#endif // OURPAINT_APP_RENDER_VIEWPORTWINDOW_H
