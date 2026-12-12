#ifndef OURPAINT_RENDER_H
#define OURPAINT_RENDER_H

#include <QColor>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QPointer>
#include <QVector>
#include <QtOpenGLWidgets/QOpenGLWidget>
#include "Primitives.h"

class QMatrix4x4;

namespace AppUI {
    class Render : protected QOpenGLFunctions {
    public:
        explicit Render(QOpenGLWidget *widget);
        ~Render();

        void initialize();
        void render(const QMatrix4x4& mvp);
        bool isInitialized() const noexcept { return initialized_; }

        void setColor(const QColor& color);
        void setSpacing(float spacing);
        void setCamera(QPointF panOffset, float zoom); // Новое

        void setPrimitives(const QVector<Primitive>& primitives);
        void setPreview(const Primitive& preview);
        void clearPreview();

    private:
        void rebuildGridGeometry();
        QVector<float> buildPrimitiveVertices(const QVector<Primitive>& prims) const;

        QPointer<QOpenGLWidget> widget_;
        QOpenGLShaderProgram program_;

        QOpenGLBuffer vbo_{QOpenGLBuffer::VertexBuffer};
        QOpenGLVertexArrayObject vao_;
        int vertexCount_ = 0;
        int primitiveVertexCount_ = 0;
        int previewVertexCount_ = 0;
        QColor color_ = QColor(200, 200, 200);
        float spacing_ = 20.0f;
        QPointF panOffset_{0, 0};
        float zoom_{1.0f};      
        bool geometryDirty_ = true;

        QOpenGLBuffer lineVbo_{QOpenGLBuffer::VertexBuffer};
        QOpenGLVertexArrayObject lineVao_;
        QVector<Primitive> primitives_;
        QVector<Primitive> previews_;
        bool linesDirty_ = false;

        bool initialized_ = false;
    };
}
#endif // OURPAINT_RENDER_H