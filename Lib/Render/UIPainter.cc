#include "UIPainter.h"

#include "../Appearance/AppTheme.h"
#include "../Controls/WidgetName.h"

#include <QColor>
#include <QOpenGLContext>
#include <QOpenGLShaderProgram>
#include <QSurfaceFormat>
#include <QVector4D>

#include <cmath>
#include <numbers>
#include <utility>

namespace {
    constexpr qint32 OPENGL_MAJOR_VERSION = 3;
    constexpr qint32 OPENGL_MINOR_VERSION = 3;
    constexpr qint32 CIRCLE_SEGMENT_COUNT = 64;
    constexpr qint32 POSITION_ATTRIBUTE = 0;
    constexpr qint32 POSITION_COMPONENTS = 2;
    constexpr qreal CIRCLE_CENTER_COORDINATE = 0.0;
    constexpr qreal CIRCLE_RADIUS = 0.35;
    constexpr auto VERTEX_SHADER = R"(
#version 330 core
layout(location = 0) in vec2 position;
void main() {
    gl_Position = vec4(position, 0.0, 1.0);
}
)";
    constexpr auto FRAGMENT_SHADER = R"(
#version 330 core
uniform vec4 fillColor;
out vec4 fragmentColor;
void main() {
    fragmentColor = fillColor;
}
)";

    QVector4D colorVector(const QColor& color) {
        return {static_cast<float>(color.redF()), static_cast<float>(color.greenF()),
                static_cast<float>(color.blueF()), static_cast<float>(color.alphaF())};
    }
}

UI::UIPainter::UIPainter(QWidget *parent) : QOpenGLWidget(parent) {
    setWidgetName(*this, WidgetName::UiPainter);

    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(OPENGL_MAJOR_VERSION, OPENGL_MINOR_VERSION);
    format.setProfile(QSurfaceFormat::CoreProfile);
    setFormat(format);

    circleVertices_.reserve(CIRCLE_SEGMENT_COUNT + 2);
    circleVertices_.append(QVector2D(CIRCLE_CENTER_COORDINATE, CIRCLE_CENTER_COORDINATE));
    for (qint32 index = 0; index <= CIRCLE_SEGMENT_COUNT; ++index) {
        const double angle = 2.0 * std::numbers::pi * index / CIRCLE_SEGMENT_COUNT;
        circleVertices_.append(QVector2D(
            static_cast<float>(CIRCLE_CENTER_COORDINATE + CIRCLE_RADIUS * std::cos(angle)),
            static_cast<float>(CIRCLE_CENTER_COORDINATE + CIRCLE_RADIUS * std::sin(angle))));
    }
}

UI::UIPainter::~UIPainter() {
    cleanupGL();
}

void UI::UIPainter::initializeGL() {
    auto *glContext = context();
    if (!glContext) {
        emit renderFailed(QStringLiteral("Could not create the OpenGL painter context."));
        return;
    }
    connect(glContext, &QOpenGLContext::aboutToBeDestroyed,
            this, &UIPainter::cleanupGL, Qt::DirectConnection);
    if (!initializeOpenGLFunctions()) {
        emit renderFailed(QStringLiteral("OpenGL 3.3 core functions are unavailable."));
        return;
    }

    shaderProgram_ = std::make_unique<QOpenGLShaderProgram>();
    assignObjectName(*shaderProgram_, QStringLiteral("ui.render.uiPainter.shader"));
    if (!shaderProgram_->addShaderFromSourceCode(QOpenGLShader::Vertex, VERTEX_SHADER) ||
        !shaderProgram_->addShaderFromSourceCode(QOpenGLShader::Fragment, FRAGMENT_SHADER) ||
        !shaderProgram_->link()) {
        emit renderFailed(QStringLiteral("Could not initialize the OpenGL painter shader: %1")
                              .arg(shaderProgram_->log()));
        return;
    }
    if (!vertexBuffer_.create() || !vertexArray_.create()) {
        emit renderFailed(QStringLiteral("Could not create the OpenGL painter buffers."));
        return;
    }
    vertexBuffer_.setUsagePattern(QOpenGLBuffer::StaticDraw);
    vertexArray_.setObjectName(QStringLiteral("ui.render.uiPainter.vertices"));
    glReady_ = true;
}

void UI::UIPainter::paintGL() {
    if (!glReady_ || !shaderProgram_) {
        return;
    }

    const QColor backgroundColor = palette().color(QPalette::Window);
    glViewport(0, 0, qRound(width() * devicePixelRatioF()), qRound(height() * devicePixelRatioF()));
    glClearColor(static_cast<float>(backgroundColor.redF()),
                 static_cast<float>(backgroundColor.greenF()),
                 static_cast<float>(backgroundColor.blueF()),
                 static_cast<float>(backgroundColor.alphaF()));
    glClear(GL_COLOR_BUFFER_BIT);

    if (!shaderProgram_->bind() || !vertexBuffer_.bind()) {
        glReady_ = false;
        emit renderFailed(QStringLiteral("Could not bind the OpenGL painter resources."));
        return;
    }
    vertexArray_.bind();
    const auto vertexBytes = static_cast<int>(circleVertices_.size() * sizeof(QVector2D));
    vertexBuffer_.allocate(circleVertices_.constData(), vertexBytes);
    shaderProgram_->enableAttributeArray(POSITION_ATTRIBUTE);
    shaderProgram_->setAttributeBuffer(POSITION_ATTRIBUTE, GL_FLOAT, 0, POSITION_COMPONENTS,
                                       sizeof(QVector2D));
    shaderProgram_->setUniformValue("fillColor", colorVector(AppTheme::currentPalette().accent));
    glDrawArrays(GL_TRIANGLE_FAN, 0, static_cast<GLsizei>(circleVertices_.size()));
    vertexArray_.release();
    vertexBuffer_.release();
    shaderProgram_->release();

    if (glGetError() != GL_NO_ERROR) {
        glReady_ = false;
        emit renderFailed(QStringLiteral("OpenGL could not render the painter circle."));
    }
}

void UI::UIPainter::cleanupGL() {
    if (QOpenGLContext *glContext = context()) {
        QObject::disconnect(glContext, &QOpenGLContext::aboutToBeDestroyed,
                            this, &UIPainter::cleanupGL);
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
