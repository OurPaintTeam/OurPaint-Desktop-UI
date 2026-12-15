#include "GridRenderThread.h"

#include <Controls/WidgetName.h>

#include <QMutexLocker>
#include <QOpenGLBuffer>
#include <QOpenGLContext>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QVector>
#include <QVector2D>
#include <QWindow>

#include <cmath>

namespace {
    constexpr qint32 MAX_GRID_LINES_PER_AXIS = 300;
    constexpr qint32 GRID_AXIS_DARKENING = 145;
    constexpr qint32 POSITION_ATTRIBUTE = 0;
    constexpr qint32 POSITION_COMPONENTS = 2;
    constexpr qint32 AXIS_VERTEX_COUNT = 4;
    constexpr double GRID_STEP_GROWTH_FACTOR = 2.0;
    constexpr double CLIP_SPAN = 2.0;
    constexpr double CLIP_EDGE = 1.0;
    constexpr auto VERTEX_SHADER = R"(
#version 330 core
layout(location = 0) in vec2 position;
void main() {
    gl_Position = vec4(position, 0.0, 1.0);
}
)";
    constexpr auto FRAGMENT_SHADER = R"(
#version 330 core
uniform vec4 lineColor;
out vec4 fragmentColor;
void main() {
    fragmentColor = lineColor;
}
)";

    QVector<QVector2D> gridVertices(const AppUI::Render::GridFrame& frame) {
        QVector<QVector2D> vertices;
        if (!frame.gridEnabled || frame.logicalSize.isEmpty() ||
            !std::isfinite(frame.step) || frame.step <= 0.0) {
            return vertices;
        }
        bool invertible = false;
        const auto inverse = frame.gridToScreen.inverted(&invertible);
        if (!invertible) {
            return vertices;
        }
        const QRectF bounds = inverse.mapRect(QRectF(QPointF{}, frame.logicalSize));
        const double span = qMax(bounds.width(), bounds.height());
        if (!std::isfinite(span) || span <= 0.0 ||
            !std::isfinite(bounds.left()) || !std::isfinite(bounds.top()) ||
            !std::isfinite(bounds.right()) || !std::isfinite(bounds.bottom())) {
            return vertices;
        }
        double step = frame.step;
        while (span / step > MAX_GRID_LINES_PER_AXIS) {
            step *= GRID_STEP_GROWTH_FACTOR;
        }
        const auto appendVertex = [&](const QPointF& world) {
            const QPointF screen = frame.gridToScreen.map(world);
            vertices.append(QVector2D(
                static_cast<float>(CLIP_SPAN * screen.x() / frame.logicalSize.width() - CLIP_EDGE),
                static_cast<float>(CLIP_EDGE - CLIP_SPAN * screen.y() / frame.logicalSize.height())));
        };
        const auto appendLines = [&](const double minimum, const double maximum, const auto& lineAt) {
            const double first = std::ceil(minimum / step) * step;
            for (qint32 index = 0; index <= MAX_GRID_LINES_PER_AXIS; ++index) {
                const double coordinate = first + index * step;
                if (!std::isfinite(coordinate) || coordinate > maximum) {
                    break;
                }
                const QLineF line = lineAt(coordinate);
                appendVertex(line.p1());
                appendVertex(line.p2());
            }
        };
        appendLines(bounds.left(), bounds.right(), [&](const double x) {
            return QLineF(x, bounds.top(), x, bounds.bottom());
        });
        appendLines(bounds.top(), bounds.bottom(), [&](const double y) {
            return QLineF(bounds.left(), y, bounds.right(), y);
        });
        appendVertex({0.0, bounds.top()});
        appendVertex({0.0, bounds.bottom()});
        appendVertex({bounds.left(), 0.0});
        appendVertex({bounds.right(), 0.0});
        return vertices;
    }
}

AppUI::Render::GridRenderThread::GridRenderThread(QWindow& surface, QObject *parent)
    : QThread(parent), surface_(surface), format_(surface.requestedFormat()) {
    UI::assignObjectName(*this, QStringLiteral("app.render.thread"));
}

AppUI::Render::GridRenderThread::~GridRenderThread() {
    stop();
}

void AppUI::Render::GridRenderThread::submitFrame(const GridFrame& frame) {
    const QMutexLocker lock(&mutex_);
    if (stopping_) {
        return;
    }
    // Keep only the newest frame while the GPU is busy.
    pendingFrame_ = frame;
    framePending_ = true;
    frameAvailable_.wakeOne();
}

void AppUI::Render::GridRenderThread::stop() {
    {
        const QMutexLocker lock(&mutex_);
        stopping_ = true;
        frameAvailable_.wakeOne();
    }
    wait();
}

void AppUI::Render::GridRenderThread::run() {
    QOpenGLContext context;
    UI::assignObjectName(context, QStringLiteral("app.render.context"));
    context.setFormat(format_);
    if (!context.create() || !context.makeCurrent(&surface_)) {
        emit renderFailed(QStringLiteral("Could not create the OpenGL render context."));
        return;
    }
    QOpenGLFunctions_3_3_Core gl;
    if (!gl.initializeOpenGLFunctions()) {
        emit renderFailed(QStringLiteral("OpenGL 3.3 is required for the grid renderer."));
        context.doneCurrent();
        return;
    }
    {
        QOpenGLShaderProgram program;
        UI::assignObjectName(program, QStringLiteral("app.render.gridShader"));
        QOpenGLBuffer buffer(QOpenGLBuffer::VertexBuffer);
        QOpenGLVertexArrayObject vertexArray;
        UI::assignObjectName(vertexArray, QStringLiteral("app.render.gridVertices"));
        if (!program.addShaderFromSourceCode(QOpenGLShader::Vertex, VERTEX_SHADER) ||
            !program.addShaderFromSourceCode(QOpenGLShader::Fragment, FRAGMENT_SHADER) ||
            !program.link() || !buffer.create() || !vertexArray.create()) {
            emit renderFailed(QStringLiteral("Could not initialize the OpenGL grid resources."));
            return;
        }
        buffer.setUsagePattern(QOpenGLBuffer::DynamicDraw);
        context.doneCurrent();

        while (true) {
            GridFrame frame;
            {
                QMutexLocker lock(&mutex_);
                while (!stopping_ && !framePending_) {
                    frameAvailable_.wait(&mutex_);
                }
                if (stopping_) {
                    break;
                }
                frame = pendingFrame_;
                framePending_ = false;
            }
            if (frame.pixelSize.isEmpty()) {
                continue;
            }
            if (!context.makeCurrent(&surface_)) {
                emit renderFailed(QStringLiteral("Could not activate the OpenGL render surface."));
                break;
            }
            gl.glViewport(0, 0, frame.pixelSize.width(), frame.pixelSize.height());
            gl.glClearColor(frame.background.redF(), frame.background.greenF(),
                            frame.background.blueF(), frame.background.alphaF());
            gl.glClear(GL_COLOR_BUFFER_BIT);
            const auto vertices = gridVertices(frame);
            if (!vertices.isEmpty()) {
                if (!program.bind() || !buffer.bind()) {
                    emit renderFailed(QStringLiteral("Could not bind the OpenGL grid resources."));
                    break;
                }
                vertexArray.bind();
                buffer.allocate(vertices.constData(), static_cast<int>(vertices.size() * sizeof(QVector2D)));
                program.enableAttributeArray(POSITION_ATTRIBUTE);
                program.setAttributeBuffer(POSITION_ATTRIBUTE, GL_FLOAT, 0, POSITION_COMPONENTS,
                                           sizeof(QVector2D));
                const auto gridVertexCount = static_cast<GLsizei>(vertices.size() - AXIS_VERTEX_COUNT);
                program.setUniformValue("lineColor", frame.grid);
                gl.glDrawArrays(GL_LINES, 0, gridVertexCount);
                program.setUniformValue("lineColor", frame.grid.darker(GRID_AXIS_DARKENING));
                gl.glDrawArrays(GL_LINES, gridVertexCount, AXIS_VERTEX_COUNT);
                vertexArray.release();
                buffer.release();
                program.release();
            }
            if (gl.glGetError() != GL_NO_ERROR) {
                emit renderFailed(QStringLiteral("OpenGL could not render the grid frame."));
                break;
            }
            context.swapBuffers(&surface_);
            context.doneCurrent();
            emit frameRendered();
        }
        // Release GPU objects on their owning thread while the surface still exists.
        if (!context.makeCurrent(&surface_)) {
            emit renderFailed(QStringLiteral("The OpenGL context was lost during cleanup."));
        }
    }
    context.doneCurrent();
}
