#ifndef OURPAINT_RENDERWIDGET_H
#define OURPAINT_RENDERWIDGET_H

#include <QtOpenGLWidgets/QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QSet>
#include <memory>
#include <QPointF>
#include <QVector>
#include <optional>

#include "../Lib/Core/DocumentTypes.h"
#include "Primitives.h"

namespace AppUI {
    class Render;

    class RenderWidget final : public QOpenGLWidget, protected QOpenGLFunctions {
        Q_OBJECT
    public:
        enum class Tool { Point, Line, Circle, Arc };

        explicit RenderWidget(QWidget* parent = nullptr);
        ~RenderWidget() override;

        void setActiveDocument(UI::DocumentId id);
        Render* renderer(UI::DocumentId id);

        void setTool(Tool tool);
        void setPrimitives(const QVector<Primitive>& prims);

        Render* sharedRenderer() const { return sharedRender_.get(); }
        const QSet<UI::DocumentId>& attachedIds() const { return attachedIds_; }

    signals:
        void primitiveAdded(UI::DocumentId id, const Primitive& prim);

    protected:
        void initializeGL() override;
        void resizeGL(int w, int h) override;
        void paintGL() override;

        void mousePressEvent(QMouseEvent *e) override;
        void mouseMoveEvent(QMouseEvent *e) override;
        void mouseReleaseEvent(QMouseEvent *e) override;
        void keyPressEvent(QKeyEvent *e) override;
        void wheelEvent(QWheelEvent *e) override;

    private:
        Render* ensureRenderer();
        QPointF mapToWorld(const QPoint& pos) const;
        QPointF snapToGrid(const QPointF& pos) const;
        std::optional<Primitive> buildPreview() const;

        std::unique_ptr<Render> sharedRender_;
        QSet<UI::DocumentId>    attachedIds_;
        UI::DocumentId          activeId_{-1};
        bool                    glReady_{false};

        Tool                    currentTool_{Tool::Line};
        QVector<QPointF>        tempPoints_;
        QVector<Primitive>      primitives_;

        QPointF                 panOffset_{0, 0};
        float                   zoom_{1.0f};

        float                   pitch_{58.0f};
        float                   yaw_{-12.0f};
        QPoint                  lastMiddleMousePos_;
        bool                    isRotating_{false};

        QPoint                  lastMousePos_;
        bool                    isPanning_{false};
    };
}

#endif // OURPAINT_RENDERWIDGET_H