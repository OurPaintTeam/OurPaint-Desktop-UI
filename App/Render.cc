#include "Render.h"

#include <QDebug>
#include <QMatrix4x4>
#include <algorithm>
#include <cmath>
#include <type_traits>

namespace {
constexpr const char *kVertexShader = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 uMvp;
void main() { gl_Position = uMvp * vec4(aPos, 1.0); }
)";

constexpr const char *kFragmentShader = R"(
#version 330 core
uniform vec4 uColor;
out vec4 FragColor;
void main() {
    // Мягкое свечение усиливается на ярких проходах.
    FragColor = uColor;
}
)";

constexpr float kPi = 3.14159265358979323846f;
}

namespace AppUI {

Render::Render(QOpenGLWidget *widget) : widget_(widget) {}

Render::~Render() {
    if (!widget_ || !initialized_) return;
    widget_->makeCurrent();
    if (vao_.isCreated()) vao_.destroy();
    if (vbo_.isCreated()) vbo_.destroy();
    if (lineVao_.isCreated()) lineVao_.destroy();
    if (lineVbo_.isCreated()) lineVbo_.destroy();
    program_.removeAllShaders();
    widget_->doneCurrent();
}

void Render::initialize() {
    if (initialized_ || !widget_) return;
    initializeOpenGLFunctions();

    if (!program_.addShaderFromSourceCode(QOpenGLShader::Vertex, kVertexShader) ||
        !program_.addShaderFromSourceCode(QOpenGLShader::Fragment, kFragmentShader) ||
        !program_.link()) {
        qWarning() << "Ошибка шейдера OpenGL:" << program_.log();
        return;
    }

    auto setupBuffer = [this](QOpenGLVertexArrayObject &vao, QOpenGLBuffer &vbo) {
        vao.create();
        vao.bind();
        vbo.create();
        vbo.setUsagePattern(QOpenGLBuffer::DynamicDraw);
        vbo.bind();
        program_.bind();
        program_.enableAttributeArray(0);
        program_.setAttributeBuffer(0, GL_FLOAT, 0, 3, 3 * sizeof(float));
        program_.release();
        vbo.release();
        vao.release();
    };
    setupBuffer(vao_, vbo_);
    setupBuffer(lineVao_, lineVbo_);

    initialized_ = true;
    geometryDirty_ = true;
    linesDirty_ = true;
}

void Render::render(const QMatrix4x4& mvp) {
    if (!initialized_) initialize();
    if (!initialized_) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

    program_.bind();
    program_.setUniformValue("uMvp", mvp);

    if (geometryDirty_) rebuildGridGeometry();
    if (vertexCount_ > 0) {
        vao_.bind();
        program_.setUniformValue("uColor", QColor(30, 75, 105, 105));
        glLineWidth(1.0f);
        glDrawArrays(GL_LINES, 0, vertexCount_);
        vao_.release();
    }

    if (linesDirty_) {
        QVector<float> all;
        primitiveVertexCount_ = 0;
        if (!primitives_.isEmpty()) {
            const QVector<float> data = buildPrimitiveVertices(primitives_);
            all += data;
            primitiveVertexCount_ = data.size() / 3;
        }
        previewVertexCount_ = 0;
        if (!previews_.isEmpty()) {
            const QVector<float> data = buildPrimitiveVertices(previews_);
            all += data;
            previewVertexCount_ = data.size() / 3;
        }
        lineVbo_.bind();
        lineVbo_.allocate(all.constData(), all.size() * int(sizeof(float)));
        lineVbo_.release();
        linesDirty_ = false;
    }

    if (primitiveVertexCount_ + previewVertexCount_ > 0) {
        lineVao_.bind();
        if (primitiveVertexCount_ > 0) {
            program_.setUniformValue("uColor", QColor(0, 155, 255, 24));
            glLineWidth(11.0f);
            glDrawArrays(GL_LINES, 0, primitiveVertexCount_);
            program_.setUniformValue("uColor", QColor(0, 185, 255, 65));
            glLineWidth(6.0f);
            glDrawArrays(GL_LINES, 0, primitiveVertexCount_);
            program_.setUniformValue("uColor", QColor(75, 220, 255, 245));
            glLineWidth(2.2f);
            glDrawArrays(GL_LINES, 0, primitiveVertexCount_);
        }
        if (previewVertexCount_ > 0) {
            const int first = primitiveVertexCount_;
            program_.setUniformValue("uColor", QColor(255, 145, 35, 35));
            glLineWidth(10.0f);
            glDrawArrays(GL_LINES, first, previewVertexCount_);
            program_.setUniformValue("uColor", QColor(255, 170, 55, 90));
            glLineWidth(5.0f);
            glDrawArrays(GL_LINES, first, previewVertexCount_);
            program_.setUniformValue("uColor", QColor(255, 205, 115, 255));
            glLineWidth(2.0f);
            glDrawArrays(GL_LINES, first, previewVertexCount_);
        }
        lineVao_.release();
    }

    glLineWidth(1.0f);
    glDisable(GL_LINE_SMOOTH);
    program_.release();
}

void Render::setColor(const QColor& color) { color_ = color; }

void Render::setSpacing(float spacing) {
    if (spacing <= 0.0f || qFuzzyCompare(spacing_, spacing)) return;
    spacing_ = spacing;
    geometryDirty_ = true;
}

void Render::setCamera(QPointF panOffset, float zoom) {
    if (panOffset_ == panOffset && qFuzzyCompare(zoom_, zoom)) return;
    panOffset_ = panOffset;
    zoom_ = zoom;
    geometryDirty_ = true;
}

void Render::rebuildGridGeometry() {
    if (!widget_) return;
    QVector<float> vertices;
    const float w = float(widget_->width());
    const float h = float(widget_->height());
    const float safeZoom = std::max(zoom_, 0.001f);
    const float halfW = (w / 2.0f) / safeZoom;
    const float halfH = (h / 2.0f) / safeZoom;
    const float extent = std::max(halfW, halfH) * 2.8f + 600.0f;
    const float left = panOffset_.x() - extent;
    const float right = panOffset_.x() + extent;
    const float bottom = panOffset_.y() - extent;
    const float top = panOffset_.y() + extent;
    const float step = std::max(spacing_, 1.0f);
    const float startX = std::floor(left / step) * step;
    const float endX = std::ceil(right / step) * step;
    const float startY = std::floor(bottom / step) * step;
    const float endY = std::ceil(top / step) * step;

    for (float x = startX; x <= endX; x += step) {
        vertices << x << bottom << -0.5f << x << top << -0.5f;
    }
    for (float y = startY; y <= endY; y += step) {
        vertices << left << y << -0.5f << right << y << -0.5f;
    }
    vertexCount_ = vertices.size() / 3;
    vbo_.bind();
    vbo_.allocate(vertices.constData(), vertices.size() * int(sizeof(float)));
    vbo_.release();
    geometryDirty_ = false;
}

void Render::setPrimitives(const QVector<Primitive>& primitives) {
    primitives_ = primitives;
    linesDirty_ = true;
}

void Render::setPreview(const Primitive& preview) {
    previews_.clear();
    previews_.append(preview);
    linesDirty_ = true;
}

void Render::clearPreview() {
    if (previews_.isEmpty()) return;
    previews_.clear();
    linesDirty_ = true;
}

QVector<float> Render::buildPrimitiveVertices(const QVector<Primitive>& prims) const {
    QVector<float> out;
    for (const auto& primitive : prims) {
        std::visit([&out](const auto& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, Point>) {
                // Точка — яркий круг с небольшим перекрестием.
                constexpr float radius = 5.5f;
                constexpr int segments = 32;
                for (int i = 0; i < segments; ++i) {
                    const float a = 2.0f * kPi * float(i) / segments;
                    const float b = 2.0f * kPi * float(i + 1) / segments;
                    out << float(arg.pos.x() + radius * std::cos(a)) << float(arg.pos.y() + radius * std::sin(a)) << 0.0f;
                    out << float(arg.pos.x() + radius * std::cos(b)) << float(arg.pos.y() + radius * std::sin(b)) << 0.0f;
                }
                out << float(arg.pos.x() - 9) << float(arg.pos.y()) << 0.0f << float(arg.pos.x() + 9) << float(arg.pos.y()) << 0.0f;
                out << float(arg.pos.x()) << float(arg.pos.y() - 9) << 0.0f << float(arg.pos.x()) << float(arg.pos.y() + 9) << 0.0f;
            } else if constexpr (std::is_same_v<T, Line>) {
                out << float(arg.start.x()) << float(arg.start.y()) << 0.0f;
                out << float(arg.end.x()) << float(arg.end.y()) << 0.0f;
            } else if constexpr (std::is_same_v<T, Circle>) {
                constexpr int segments = 180;
                for (int i = 0; i < segments; ++i) {
                    const float a = 2.0f * kPi * float(i) / segments;
                    const float b = 2.0f * kPi * float(i + 1) / segments;
                    out << float(arg.center.x() + arg.radius * std::cos(a)) << float(arg.center.y() + arg.radius * std::sin(a)) << 0.0f;
                    out << float(arg.center.x() + arg.radius * std::cos(b)) << float(arg.center.y() + arg.radius * std::sin(b)) << 0.0f;
                }
            } else if constexpr (std::is_same_v<T, Arc>) {
                const double x1 = arg.start.x(), y1 = arg.start.y();
                const double x2 = arg.end.x(), y2 = arg.end.y();
                const double x3 = arg.radiusPoint.x(), y3 = arg.radiusPoint.y();
                const double d = 2.0 * (x1 * (y2-y3) + x2 * (y3-y1) + x3 * (y1-y2));
                if (std::abs(d) < 1e-8) return;
                const double q1 = x1*x1 + y1*y1, q2 = x2*x2 + y2*y2, q3 = x3*x3 + y3*y3;
                const double cx = (q1*(y2-y3) + q2*(y3-y1) + q3*(y1-y2)) / d;
                const double cy = (q1*(x3-x2) + q2*(x1-x3) + q3*(x2-x1)) / d;
                const double radius = std::hypot(x1-cx, y1-cy);
                const double a1 = std::atan2(y1-cy, x1-cx);
                const double am = std::atan2(y3-cy, x3-cx);
                double a2 = std::atan2(y2-cy, x2-cx);
                auto positive = [](double a) { while (a < 0) a += 2.0 * double(kPi); while (a >= 2.0 * double(kPi)) a -= 2.0 * double(kPi); return a; };
                const double ccwEnd = positive(a2-a1);
                const double ccwMid = positive(am-a1);
                double sweep = (ccwMid <= ccwEnd) ? ccwEnd : ccwEnd - 2.0 * double(kPi);
                constexpr int segments = 128;
                for (int i = 0; i < segments; ++i) {
                    const double a = a1 + sweep * double(i) / segments;
                    const double b = a1 + sweep * double(i+1) / segments;
                    out << float(cx + radius*std::cos(a)) << float(cy + radius*std::sin(a)) << 0.0f;
                    out << float(cx + radius*std::cos(b)) << float(cy + radius*std::sin(b)) << 0.0f;
                }
            }
        }, primitive);
    }
    return out;
}

} // namespace AppUI
