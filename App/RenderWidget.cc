#include "RenderWidget.h"
#include "Render.h"

#include <QOpenGLContext>
#include <QMatrix4x4>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QKeyEvent>
#include <QCursor>
#include <QSurfaceFormat>
#include <algorithm>
#include <cmath>

namespace AppUI {

    RenderWidget::RenderWidget(QWidget* parent) : QOpenGLWidget(parent) {
        // Шейдеры рендера используют GLSL 3.30 Core.
        QSurfaceFormat fmt = format();
        if (fmt.majorVersion() < 3 || (fmt.majorVersion() == 3 && fmt.minorVersion() < 3)) {
            fmt.setVersion(3, 3);
            fmt.setProfile(QSurfaceFormat::CoreProfile);
            fmt.setDepthBufferSize(24);
            fmt.setSamples(4);
            setFormat(fmt);
        }
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
    }

    RenderWidget::~RenderWidget() {
        sharedRender_.reset();
    }

    void RenderWidget::setActiveDocument(UI::DocumentId id) {
        if (activeId_ == id) { return; }
        activeId_ = id;
        if (id >= 0) { attachedIds_.insert(id); }
        tempPoints_.clear();
        update();
    }

    void RenderWidget::setTool(Tool tool) {
        currentTool_ = tool;
        tempPoints_.clear();
        update();
    }

    void RenderWidget::setPrimitives(const QVector<Primitive>& prims) {
        primitives_ = prims;
        update();
    }

    Render* RenderWidget::renderer(UI::DocumentId id) {
        if (id < 0) { return nullptr; }
        attachedIds_.insert(id);
        return ensureRenderer();
    }

    Render* RenderWidget::ensureRenderer() {
        if (sharedRender_) { return sharedRender_.get(); }
        auto render = std::make_unique<Render>(this);
        render->setColor(QColor(200, 200, 200));
        sharedRender_ = std::move(render);
        return sharedRender_.get();
    }

    void RenderWidget::initializeGL() {
        initializeOpenGLFunctions();
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_MULTISAMPLE);
        glReady_ = true;
        if (activeId_ >= 0) { ensureRenderer(); }
    }

    void RenderWidget::resizeGL(int w, int h) {
        glViewport(0, 0, w, h);
    }

    // Универсальный перевод экранных координат в мировые (с учетом 3D поворота)
    QPointF RenderWidget::mapToWorld(const QPoint& pos) const {
        float x_ndc = (pos.x() / (float)width()) * 2.0f - 1.0f;
        float y_ndc = 1.0f - (pos.y() / (float)height()) * 2.0f;

        QMatrix4x4 mvp;
        mvp.ortho(-width() / 2.0f, width() / 2.0f, -height() / 2.0f, height() / 2.0f, -100000.0f, 100000.0f);
        mvp.rotate(pitch_, 1.0f, 0.0f, 0.0f);
        mvp.rotate(yaw_, 0.0f, 1.0f, 0.0f);
        mvp.scale(zoom_, zoom_, zoom_);
        mvp.translate(-panOffset_.x(), -panOffset_.y(), 0.0f);

        bool ok;
        QMatrix4x4 inv = mvp.inverted(&ok);
        if (!ok) return QPointF(0, 0);

        QVector4D nearPlane(x_ndc, y_ndc, -1.0f, 1.0f);
        QVector4D farPlane(x_ndc, y_ndc, 1.0f, 1.0f);

        QVector4D nearWorld = inv * nearPlane;
        QVector4D farWorld = inv * farPlane;

        nearWorld /= nearWorld.w();
        farWorld /= farWorld.w();

        QVector3D dir = (farWorld - nearWorld).toVector3D().normalized();
        if (std::abs(dir.z()) < 1e-6) return QPointF(0, 0);
        float t = -nearWorld.z() / dir.z();

        return QPointF(nearWorld.x() + dir.x() * t, nearWorld.y() + dir.y() * t);
    }

    QPointF RenderWidget::snapToGrid(const QPointF& pos) const {
        float baseSpacing = 20.0f;
        float screenSpacing = baseSpacing * zoom_;
        if (screenSpacing < 15.0f) {
            baseSpacing *= std::pow(2.0f, std::ceil(std::log2(15.0f / screenSpacing)));
        } else if (screenSpacing > 60.0f) {
            baseSpacing /= std::pow(2.0f, std::ceil(std::log2(screenSpacing / 60.0f)));
        }
        return QPointF(std::round(pos.x() / baseSpacing) * baseSpacing,
                       std::round(pos.y() / baseSpacing) * baseSpacing);
    }

    std::optional<Primitive> RenderWidget::buildPreview() const {
        if (tempPoints_.isEmpty() || !isVisible()) return std::nullopt;
        QPointF mousePos = snapToGrid(mapToWorld(mapFromGlobal(QCursor::pos())));

        if (currentTool_ == Tool::Line && tempPoints_.size() == 1) {
            return Line{tempPoints_[0], mousePos};
        }
        if (currentTool_ == Tool::Circle && tempPoints_.size() == 1) {
            float r = std::hypot(mousePos.x() - tempPoints_[0].x(), mousePos.y() - tempPoints_[0].y());
            return Circle{tempPoints_[0], r};
        }
        if (currentTool_ == Tool::Arc) {
            if (tempPoints_.size() == 1) return Line{tempPoints_[0], mousePos};
            if (tempPoints_.size() == 2) return Arc{tempPoints_[0], tempPoints_[1], mousePos};
        }
        return std::nullopt;
    }

    void RenderWidget::paintGL() {
        glClearColor(0.012f, 0.025f, 0.045f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (!glReady_ || activeId_ < 0) { return; }
        Render* r = ensureRenderer();
        if (!r) { return; }

        float baseSpacing = 20.0f;
        float screenSpacing = baseSpacing * zoom_;
        if (screenSpacing < 15.0f) {
            baseSpacing *= std::pow(2.0f, std::ceil(std::log2(15.0f / screenSpacing)));
        } else if (screenSpacing > 60.0f) {
            baseSpacing /= std::pow(2.0f, std::ceil(std::log2(screenSpacing / 60.0f)));
        }

        r->setSpacing(baseSpacing);
        r->setCamera(panOffset_, zoom_);

        r->setPrimitives(primitives_);
        if (auto preview = buildPreview()) {
            r->setPreview(*preview);
        } else {
            r->clearPreview();
        }

        const float w = width();
        const float h = height();

        QMatrix4x4 mvp;
        mvp.ortho(-w / 2.0f, w / 2.0f, -h / 2.0f, h / 2.0f, -100000.0f, 100000.0f);
        mvp.rotate(pitch_, 1.0f, 0.0f, 0.0f);
        mvp.rotate(yaw_, 0.0f, 1.0f, 0.0f);
        mvp.scale(zoom_, zoom_, zoom_);
        mvp.translate(-panOffset_.x(), -panOffset_.y(), 0.0f);

        r->render(mvp);
    }

    void RenderWidget::mousePressEvent(QMouseEvent *e) {
        if (e->button() == Qt::RightButton) {
            isPanning_ = true;
            lastMousePos_ = e->pos();
            setCursor(Qt::ClosedHandCursor);
            return;
        }
        if (e->button() == Qt::MiddleButton) {
            isRotating_ = true;
            lastMiddleMousePos_ = e->pos();
            return;
        }
        if (e->button() != Qt::LeftButton) return;

        QPointF pos = snapToGrid(mapToWorld(e->pos()));

        if (currentTool_ == Tool::Point) {
            emit primitiveAdded(activeId_, Point{pos});
        }
        else if (currentTool_ == Tool::Line) {
            if (tempPoints_.isEmpty()) tempPoints_.append(pos);
            else {
                emit primitiveAdded(activeId_, Line{tempPoints_[0], pos});
                tempPoints_.clear();
            }
        }
        else if (currentTool_ == Tool::Circle) {
            if (tempPoints_.isEmpty()) tempPoints_.append(pos);
            else {
                float r = std::hypot(pos.x() - tempPoints_[0].x(), pos.y() - tempPoints_[0].y());
                emit primitiveAdded(activeId_, Circle{tempPoints_[0], r});
                tempPoints_.clear();
            }
        }
        else if (currentTool_ == Tool::Arc) {
            tempPoints_.append(pos);
            if (tempPoints_.size() == 3) {
                emit primitiveAdded(activeId_, Arc{tempPoints_[0], tempPoints_[1], tempPoints_[2]});
                tempPoints_.clear();
            }
        }
        update();
    }

    void RenderWidget::mouseMoveEvent(QMouseEvent *e) {
        if (isPanning_ && (e->buttons() & Qt::RightButton)) {
            QPoint delta = e->pos() - lastMousePos_;
            panOffset_ -= QPointF(delta.x() / zoom_, -delta.y() / zoom_);
            lastMousePos_ = e->pos();
            update();
            return;
        }
        if (isRotating_ && (e->buttons() & Qt::MiddleButton)) {
            QPoint delta = e->pos() - lastMiddleMousePos_;
            yaw_ += delta.x() * 0.5f;
            pitch_ += delta.y() * 0.5f;
            pitch_ = std::clamp(pitch_, -89.0f, 89.0f);
            lastMiddleMousePos_ = e->pos();
            update();
            return;
        }
        update();
        QOpenGLWidget::mouseMoveEvent(e);
    }

    void RenderWidget::mouseReleaseEvent(QMouseEvent *e) {
        if (e->button() == Qt::RightButton) {
            isPanning_ = false;
            unsetCursor();
        }
        if (e->button() == Qt::MiddleButton) {
            isRotating_ = false;
        }
        QOpenGLWidget::mouseReleaseEvent(e);
    }

    void RenderWidget::keyPressEvent(QKeyEvent *e) {
        if (e->key() == Qt::Key_Escape) {
            tempPoints_.clear();
            update();
        }
        QOpenGLWidget::keyPressEvent(e);
    }

    void RenderWidget::wheelEvent(QWheelEvent *e) {
        float zoomFactor = 1.15f;
        float oldZoom = zoom_;

        if (e->angleDelta().y() > 0) {
            zoom_ *= zoomFactor;
        } else if (e->angleDelta().y() < 0) {
            zoom_ /= zoomFactor;
        }
        zoom_ = std::clamp(zoom_, 0.1f, 20.0f);

        QPointF mousePos = e->position();
        QPointF worldPos = (mousePos - QPointF(width() / 2.0f, height() / 2.0f)) / oldZoom + panOffset_;
        panOffset_ = worldPos - (mousePos - QPointF(width() / 2.0f, height() / 2.0f)) / zoom_;

        update();
        e->accept();
    }

} // namespace AppUI