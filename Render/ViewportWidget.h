#ifndef OURPAINT_RENDER_VIEWPORTWIDGET_H
#define OURPAINT_RENDER_VIEWPORTWIDGET_H

#include <Core/Scene/Scene.h>

#include <QColor>
#include <QMatrix4x4>
#include <QOpenGLWidget>
#include <QPoint>
#include <QPointF>

#include <memory>
#include <optional>

class QMouseEvent;
class QPainter;
class QWheelEvent;

namespace Render {
    enum class InteractionTool {
        Selection,
        Point,
        Line,
        AuxiliaryToggle
    };

    class ViewportWidget final : public QOpenGLWidget {
        Q_OBJECT

    public:
        explicit ViewportWidget(QWidget *parent = nullptr);

        void setScene(std::shared_ptr<const Core::Scene> scene);
        void setInteractionTool(InteractionTool tool);
        void setGrid(bool enabled, double step);
        void setConstraintRenderingEnabled(bool enabled);
        void setRenderColors(QColor background, QColor grid, QColor primary,
                             QColor auxiliary, QColor subElement);

    signals:
        void pointCreationRequested(Core::Point3 position);
        void lineCreationRequested(Core::Point3 start, Core::Point3 end);
        void auxiliaryToggleRequested(quint64 entityId);

    protected:
        void paintGL() override;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseMoveEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void wheelEvent(QWheelEvent *event) override;
        void leaveEvent(QEvent *event) override;

    private:
        QMatrix4x4 viewProjection() const;
        Core::ClipVolume viewClipVolume() const;
        std::optional<QPointF> project(Core::Point3 point) const;
        std::optional<Core::Point3> pointOnWorkPlane(QPointF screenPoint) const;
        std::optional<Core::ElementId> hitTest(QPointF screenPoint) const;
        void drawGrid(QPainter& painter, const Core::ClipVolume& clipVolume) const;
        void drawScene(QPainter& painter, const Core::ClipVolume& clipVolume) const;
        void drawLineBatch(QPainter& painter, const Core::ClipVolume& clipVolume,
                           std::span<const Core::LineEntity> lines, const QColor& color,
                           Qt::PenStyle style, double width) const;
        void panBy(QPoint previousPosition, QPoint currentPosition);

        std::shared_ptr<const Core::Scene> scene_;
        InteractionTool interactionTool_{InteractionTool::Selection};
        QColor backgroundColor_{QStringLiteral("#F4F4F6")};
        QColor gridColor_{QStringLiteral("#D0D0D4")};
        QColor primaryColor_{QStringLiteral("#000000")};
        QColor auxiliaryColor_{QStringLiteral("#0066FF")};
        QColor subElementColor_{QStringLiteral("#0066FF")};
        double gridStep_{1.0};
        double viewHeight_{24.0};
        double cameraDistance_{36.0};
        double cameraAzimuthDegrees_{-45.0};
        double cameraElevationDegrees_{45.0};
        Core::Point3 cameraTarget_{};
        QPoint lastMousePosition_;
        QPointF cursorPosition_;
        std::optional<Core::Point3> pendingLineStart_;
        std::optional<Core::Point3> previewPosition_;
        bool gridEnabled_{true};
        bool constraintRenderingEnabled_{true};
        bool panning_{false};
        bool orbiting_{false};
    };
}

#endif // OURPAINT_RENDER_VIEWPORTWIDGET_H
