#include "ViewportWindow.h"

#include <Controls/WidgetName.h>

#include <QMouseEvent>
#include <QOpenGLContext>
#include <QOpenGLShaderProgram>
#include <QSurfaceFormat>
#include <QVector4D>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
    constexpr qint32 OPENGL_MAJOR_VERSION = 3;
    constexpr qint32 OPENGL_MINOR_VERSION = 3;
    constexpr qint32 MAX_GRID_LINES_PER_AXIS = 300;
    constexpr qint32 GRID_AXIS_DARKENING = 145;
    constexpr qint32 POSITION_ATTRIBUTE = 0;
    constexpr qint32 POSITION_COMPONENTS = 2;
    constexpr qint32 AXIS_VERTEX_COUNT = 4;
    constexpr double MIN_VIEW_HEIGHT = 0.1;
    constexpr double MAX_VIEW_HEIGHT = 100000.0;
    constexpr double MIN_ELEVATION = 5.0;
    constexpr double MAX_ELEVATION = 85.0;
    constexpr double ORBIT_DEGREES_PER_PIXEL = 0.5;
    constexpr double ZOOM_FACTOR_PER_NOTCH = 0.12;
    constexpr double WHEEL_UNITS_PER_NOTCH = 120.0;
    constexpr double FULL_TO_HALF = 0.5;
    constexpr double GRID_STEP_GROWTH_FACTOR = 2.0;
    constexpr double CLIP_SPAN = 2.0;
    constexpr double CLIP_EDGE = 1.0;
    constexpr double FULL_TURN_DEGREES = 360.0;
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

    QVector4D colorVector(const QColor& color) {
        return {static_cast<float>(color.redF()), static_cast<float>(color.greenF()),
                static_cast<float>(color.blueF()), static_cast<float>(color.alphaF())};
    }
}

Render::ViewportWindow::ViewportWindow(QWindow *parent)
    : QOpenGLWindow(QOpenGLWindow::NoPartialUpdate, parent) {
    UI::assignObjectName(*this, UI::objectNameFor(UI::WidgetName::RenderCanvas));
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(OPENGL_MAJOR_VERSION, OPENGL_MINOR_VERSION);
    format.setProfile(QSurfaceFormat::CoreProfile);
    setFormat(format);
}

Render::ViewportWindow::~ViewportWindow() {
    cleanupGL();
}

void Render::ViewportWindow::initializeGL() {
    auto *glContext = context();
    if (!glContext) {
        emit renderFailed(QStringLiteral("Could not create the OpenGL render context."));
        return;
    }
    connect(glContext, &QOpenGLContext::aboutToBeDestroyed,
            this, &ViewportWindow::cleanupGL, Qt::DirectConnection);
    if (!initializeOpenGLFunctions()) {
        emit renderFailed(QStringLiteral("OpenGL 3.3 core functions are unavailable."));
        return;
    }

    shaderProgram_ = std::make_unique<QOpenGLShaderProgram>();
    shaderProgram_->setObjectName(QStringLiteral("app.render.gridShader"));
    if (!shaderProgram_->addShaderFromSourceCode(QOpenGLShader::Vertex, VERTEX_SHADER) ||
        !shaderProgram_->addShaderFromSourceCode(QOpenGLShader::Fragment, FRAGMENT_SHADER) ||
        !shaderProgram_->link()) {
        emit renderFailed(QStringLiteral("Could not initialize the OpenGL grid shader: %1")
                              .arg(shaderProgram_->log()));
        return;
    }
    if (!vertexBuffer_.create() || !vertexArray_.create()) {
        emit renderFailed(QStringLiteral("Could not create the OpenGL grid buffers."));
        return;
    }
    vertexBuffer_.setUsagePattern(QOpenGLBuffer::DynamicDraw);
    vertexArray_.setObjectName(QStringLiteral("app.render.gridVertices"));
    glReady_ = true;
}

void Render::ViewportWindow::setGrid(const bool enabled, const double step) {
    if (!std::isfinite(step) || step <= 0.0) {
        return;
    }
    gridEnabled_ = enabled;
    gridStep_ = step;
    update();
}

void Render::ViewportWindow::setRenderColors(QColor background, QColor grid) {
    if (!background.isValid() || !grid.isValid()) {
        return;
    }
    backgroundColor_ = std::move(background);
    gridColor_ = std::move(grid);
    update();
}

void Render::ViewportWindow::paintGL() {
    if (!glReady_ || !shaderProgram_) {
        return;
    }
    glViewport(0, 0, qRound(width() * devicePixelRatio()), qRound(height() * devicePixelRatio()));
    glClearColor(static_cast<float>(backgroundColor_.redF()),
                 static_cast<float>(backgroundColor_.greenF()),
                 static_cast<float>(backgroundColor_.blueF()),
                 static_cast<float>(backgroundColor_.alphaF()));
    glClear(GL_COLOR_BUFFER_BIT);
    if (!gridEnabled_) {
        return;
    }

    const auto vertices = gridVertices();
    if (vertices.size() < AXIS_VERTEX_COUNT) {
        return;
    }
    if (!shaderProgram_->bind() || !vertexBuffer_.bind()) {
        emit renderFailed(QStringLiteral("Could not bind the OpenGL grid resources."));
        return;
    }
    vertexArray_.bind();
    const auto vertexBytes = static_cast<int>(vertices.size() * sizeof(QVector2D));
    vertexBuffer_.allocate(vertices.constData(), vertexBytes);
    shaderProgram_->enableAttributeArray(POSITION_ATTRIBUTE);
    shaderProgram_->setAttributeBuffer(POSITION_ATTRIBUTE, GL_FLOAT, 0, POSITION_COMPONENTS,
                                       sizeof(QVector2D));

    const auto gridVertexCount = static_cast<GLsizei>(vertices.size() - AXIS_VERTEX_COUNT);
    shaderProgram_->setUniformValue("lineColor", colorVector(gridColor_));
    glDrawArrays(GL_LINES, 0, gridVertexCount);
    shaderProgram_->setUniformValue("lineColor", colorVector(gridColor_.darker(GRID_AXIS_DARKENING)));
    glDrawArrays(GL_LINES, gridVertexCount, AXIS_VERTEX_COUNT);

    vertexArray_.release();
    vertexBuffer_.release();
    shaderProgram_->release();
    if (glGetError() != GL_NO_ERROR) {
        emit renderFailed(QStringLiteral("OpenGL could not render the grid."));
    }
}

QTransform Render::ViewportWindow::gridToScreen() const {
    const double azimuth = qDegreesToRadians(azimuth_);
    const double elevation = qDegreesToRadians(elevation_);
    const double scale = static_cast<double>(height()) / viewHeight_;
    const double tiltedScale = scale * std::sin(elevation);
    const QTransform orientation(-scale * std::sin(azimuth), tiltedScale * std::cos(azimuth),
                                  scale * std::cos(azimuth), tiltedScale * std::sin(azimuth),
                                  0.0, 0.0);
    const QPointF screenCenter(width() * FULL_TO_HALF, height() * FULL_TO_HALF);
    const QPointF offset = screenCenter - orientation.map(center_);
    return {orientation.m11(), orientation.m12(), orientation.m21(), orientation.m22(),
            offset.x(), offset.y()};
}

QVector<QVector2D> Render::ViewportWindow::gridVertices() const {
    QVector<QVector2D> vertices;
    if (size().isEmpty() || !std::isfinite(gridStep_) || gridStep_ <= 0.0) {
        return vertices;
    }
    const QTransform transform = gridToScreen();
    bool invertible = false;
    const auto inverse = transform.inverted(&invertible);
    if (!invertible) {
        return vertices;
    }
    const QRectF bounds = inverse.mapRect(QRectF(QPointF{}, size()));
    const double span = std::max(bounds.width(), bounds.height());
    if (!std::isfinite(span) || span <= 0.0 ||
        !std::isfinite(bounds.left()) || !std::isfinite(bounds.top()) ||
        !std::isfinite(bounds.right()) || !std::isfinite(bounds.bottom())) {
        return vertices;
    }
    double step = gridStep_;
    while (span / step > MAX_GRID_LINES_PER_AXIS) {
        step *= GRID_STEP_GROWTH_FACTOR;
    }
    const auto appendVertex = [&](const QPointF& world) {
        const QPointF screen = transform.map(world);
        vertices.append(QVector2D(
            static_cast<float>(CLIP_SPAN * screen.x() / width() - CLIP_EDGE),
            static_cast<float>(CLIP_EDGE - CLIP_SPAN * screen.y() / height())));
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

void Render::ViewportWindow::cleanupGL() {
    if (QOpenGLContext *glContext = context()) {
        QObject::disconnect(glContext, &QOpenGLContext::aboutToBeDestroyed,
                            this, &ViewportWindow::cleanupGL);
    }

    const bool hasResources = shaderProgram_ || vertexBuffer_.isCreated() || vertexArray_.isCreated();
    if (!hasResources || !context() || !context()->isValid()) {
        glReady_ = false;
        return;
    }
    makeCurrent();
    vertexArray_.destroy();
    vertexBuffer_.destroy();
    shaderProgram_.reset();
    doneCurrent();
    glReady_ = false;
}

void Render::ViewportWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        panning_ = event->button() == Qt::MiddleButton;
        orbiting_ = event->button() == Qt::RightButton;
        lastMousePosition_ = event->position();
        event->accept();
        return;
    }
    QOpenGLWindow::mousePressEvent(event);
}

void Render::ViewportWindow::mouseMoveEvent(QMouseEvent *event) {
    const QPointF position = event->position();
    if (panning_) {
        bool invertible = false;
        const auto inverse = gridToScreen().inverted(&invertible);
        if (invertible) {
            center_ += inverse.map(lastMousePosition_) - inverse.map(position);
        }
    } else if (orbiting_) {
        const QPointF delta = position - lastMousePosition_;
        azimuth_ = std::remainder(azimuth_ + delta.x() * ORBIT_DEGREES_PER_PIXEL,
                                  FULL_TURN_DEGREES);
        elevation_ = std::clamp(elevation_ + delta.y() * ORBIT_DEGREES_PER_PIXEL,
                                MIN_ELEVATION, MAX_ELEVATION);
    } else {
        QOpenGLWindow::mouseMoveEvent(event);
        return;
    }
    lastMousePosition_ = position;
    update();
    event->accept();
}

void Render::ViewportWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        if (event->button() == Qt::MiddleButton) {
            panning_ = false;
        } else {
            orbiting_ = false;
        }
        event->accept();
        return;
    }
    QOpenGLWindow::mouseReleaseEvent(event);
}

void Render::ViewportWindow::wheelEvent(QWheelEvent *event) {
    bool invertible = false;
    const auto before = gridToScreen().inverted(&invertible);
    if (!invertible) {
        QOpenGLWindow::wheelEvent(event);
        return;
    }
    const double notches = event->angleDelta().y() / WHEEL_UNITS_PER_NOTCH;
    const double zoom = std::exp(-notches * ZOOM_FACTOR_PER_NOTCH);
    viewHeight_ = std::clamp(viewHeight_ * zoom, MIN_VIEW_HEIGHT, MAX_VIEW_HEIGHT);
    const auto after = gridToScreen().inverted(&invertible);
    if (invertible) {
        center_ += before.map(event->position()) - after.map(event->position());
    }
    update();
    event->accept();
}
