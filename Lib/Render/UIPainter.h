#ifndef OURPAINT_UI_RENDER_UIPAINTER_H
#define OURPAINT_UI_RENDER_UIPAINTER_H

#include <QOpenGLBuffer>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QVector>
#include <QVector2D>

#include <memory>

class QOpenGLShaderProgram;

namespace UI {
    class UIPainter final : public QOpenGLWidget, protected QOpenGLFunctions_3_3_Core {
        Q_OBJECT

    public:
        explicit UIPainter(QWidget *parent = nullptr);
        ~UIPainter() override;

    signals:
        void renderFailed(const QString& message);

    protected:
        void initializeGL() override;
        void paintGL() override;

    private:
        void cleanupGL();

        std::unique_ptr<QOpenGLShaderProgram> shaderProgram_;
        QOpenGLBuffer vertexBuffer_{QOpenGLBuffer::VertexBuffer};
        QOpenGLVertexArrayObject vertexArray_;
        QVector<QVector2D> circleVertices_;
        bool glReady_{false};
    };
}

#endif // OURPAINT_UI_RENDER_UIPAINTER_H
