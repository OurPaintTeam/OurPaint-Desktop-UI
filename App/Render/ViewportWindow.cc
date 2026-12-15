#include "ViewportWindow.h"

#include "GridRenderThread.h"

#include <Controls/WidgetName.h>

#include <QMouseEvent>
#include <QOpenGLContext>
#include <QPlatformSurfaceEvent>
#include <QPointer>
#include <QSurfaceFormat>
#include <QWheelEvent>
#include <QtMath>

#include <cmath>
#include <utility>

namespace {
    constexpr qint32 OPENGL_MAJOR_VERSION = 3;
    constexpr qint32 OPENGL_MINOR_VERSION = 3;
    constexpr qint32 SWAP_INTERVAL = 1;
    constexpr double MIN_VIEW_HEIGHT = 0.1;
    constexpr double MAX_VIEW_HEIGHT = 100000.0;
    constexpr double MIN_ELEVATION = 5.0;
    constexpr double MAX_ELEVATION = 85.0;
    constexpr double ORBIT_DEGREES_PER_PIXEL = 0.5;
    constexpr double ZOOM_FACTOR_PER_NOTCH = 0.12;
    constexpr double WHEEL_UNITS_PER_NOTCH = 120.0;
    constexpr double FULL_TO_HALF = 0.5;
    constexpr double FULL_TURN_DEGREES = 360.0;
}

AppUI::Render::ViewportWindow::ViewportWindow(QWindow *parent) : QWindow(parent) {
    UI::assignObjectName(*this, UI::objectNameFor(UI::WidgetName::RenderCanvas));
    setSurfaceType(QSurface::OpenGLSurface);
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(OPENGL_MAJOR_VERSION, OPENGL_MINOR_VERSION);
    format.setProfile(QSurfaceFormat::CoreProfile);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    format.setSwapInterval(SWAP_INTERVAL);
    setFormat(format);
}

AppUI::Render::ViewportWindow::~ViewportWindow() {
    stopRenderer();
}

void AppUI::Render::ViewportWindow::setGrid(const bool enabled, const double step) {
    if (!std::isfinite(step) || step <= 0.0) {
        return;
    }
    gridEnabled_ = enabled;
    gridStep_ = step;
    requestUpdate();
}

void AppUI::Render::ViewportWindow::setRenderColors(QColor background, QColor grid) {
    if (!background.isValid() || !grid.isValid()) {
        return;
    }
    backgroundColor_ = std::move(background);
    gridColor_ = std::move(grid);
    requestUpdate();
}

bool AppUI::Render::ViewportWindow::event(QEvent *event) {
    if (event->type() == QEvent::UpdateRequest) {
        submitFrame();
        return true;
    }
    if (event->type() == QEvent::PlatformSurface) {
        const auto *surfaceEvent = static_cast<QPlatformSurfaceEvent *>(event);
        if (surfaceEvent->surfaceEventType() == QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed) {
            stopRenderer();
        }
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    if (event->type() == QEvent::DevicePixelRatioChange) {
        requestUpdate();
    }
#endif
    if (event->type() == QEvent::FocusOut) {
        panning_ = false;
        orbiting_ = false;
    }
    return QWindow::event(event);
}

void AppUI::Render::ViewportWindow::exposeEvent(QExposeEvent *event) {
    QWindow::exposeEvent(event);
    if (isExposed()) {
        submitFrame();
    }
}

void AppUI::Render::ViewportWindow::resizeEvent(QResizeEvent *event) {
    QWindow::resizeEvent(event);
    requestUpdate();
}

void AppUI::Render::ViewportWindow::submitFrame() {
    if (!isExposed() || size().isEmpty() || renderFailed_) {
        return;
    }
    if (!renderer_) {
        if (!QOpenGLContext::supportsThreadedOpenGL()) {
            renderFailed_ = true;
            emit renderFailed(QStringLiteral("Threaded OpenGL is not supported on this platform."));
            return;
        }
        renderer_ = std::make_unique<GridRenderThread>(*this);
        connect(renderer_.get(), &GridRenderThread::frameRendered,
                this, &ViewportWindow::frameRendered, Qt::QueuedConnection);
        const QPointer<GridRenderThread> renderer = renderer_.get();
        connect(renderer_.get(), &GridRenderThread::renderFailed, this, [this, renderer](const QString& message) {
            if (!renderer || renderer_.get() != renderer.data()) {
                return;
            }
            renderFailed_ = true;
            emit renderFailed(message);
        }, Qt::QueuedConnection);
        renderer_->start();
    }
    const QSize pixelSize(qRound(width() * devicePixelRatio()), qRound(height() * devicePixelRatio()));
    renderer_->submitFrame({pixelSize, size(), gridToScreen(), backgroundColor_, gridColor_,
                             gridStep_, gridEnabled_});
}

void AppUI::Render::ViewportWindow::stopRenderer() {
    if (renderer_) {
        disconnect(renderer_.get(), nullptr, this, nullptr);
        renderer_->stop();
        renderer_.reset();
    }
    renderFailed_ = false;
}

QTransform AppUI::Render::ViewportWindow::gridToScreen() const {
    const double azimuth = qDegreesToRadians(azimuth_);
    const double elevation = qDegreesToRadians(elevation_);
    const double scale = static_cast<double>(height()) / viewHeight_;
    const double tiltedScale = scale * std::sin(elevation);
    const QTransform orientation(-scale * std::sin(azimuth), tiltedScale * std::cos(azimuth),
                                  scale * std::cos(azimuth), tiltedScale * std::sin(azimuth), 0.0, 0.0);
    const QPointF screenCenter(width() * FULL_TO_HALF, height() * FULL_TO_HALF);
    const QPointF offset = screenCenter - orientation.map(center_);
    return {orientation.m11(), orientation.m12(), orientation.m21(), orientation.m22(),
            offset.x(), offset.y()};
}

void AppUI::Render::ViewportWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        panning_ = event->button() == Qt::MiddleButton;
        orbiting_ = event->button() == Qt::RightButton;
        lastMousePosition_ = event->position();
        event->accept();
        return;
    }
    QWindow::mousePressEvent(event);
}

void AppUI::Render::ViewportWindow::mouseMoveEvent(QMouseEvent *event) {
    const QPointF position = event->position();
    if (panning_) {
        bool invertible = false;
        const auto inverse = gridToScreen().inverted(&invertible);
        if (invertible) {
            center_ += inverse.map(lastMousePosition_) - inverse.map(position);
        }
    } else if (orbiting_) {
        const QPointF delta = position - lastMousePosition_;
        azimuth_ = std::remainder(azimuth_ + delta.x() * ORBIT_DEGREES_PER_PIXEL, FULL_TURN_DEGREES);
        elevation_ = qBound(MIN_ELEVATION, elevation_ + delta.y() * ORBIT_DEGREES_PER_PIXEL, MAX_ELEVATION);
    } else {
        QWindow::mouseMoveEvent(event);
        return;
    }
    lastMousePosition_ = position;
    requestUpdate();
    event->accept();
}

void AppUI::Render::ViewportWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        if (event->button() == Qt::MiddleButton) {
            panning_ = false;
        } else {
            orbiting_ = false;
        }
        event->accept();
        return;
    }
    QWindow::mouseReleaseEvent(event);
}

void AppUI::Render::ViewportWindow::wheelEvent(QWheelEvent *event) {
    bool invertible = false;
    const auto before = gridToScreen().inverted(&invertible);
    if (!invertible) {
        QWindow::wheelEvent(event);
        return;
    }
    const double notches = event->angleDelta().y() / WHEEL_UNITS_PER_NOTCH;
    const double zoom = std::exp(-notches * ZOOM_FACTOR_PER_NOTCH);
    viewHeight_ = qBound(MIN_VIEW_HEIGHT, viewHeight_ * zoom, MAX_VIEW_HEIGHT);
    const auto after = gridToScreen().inverted(&invertible);
    if (invertible) {
        center_ += before.map(event->position()) - after.map(event->position());
    }
    requestUpdate();
    event->accept();
}
