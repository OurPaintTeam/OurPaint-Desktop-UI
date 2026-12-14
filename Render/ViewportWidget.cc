#include "ViewportWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QVector>
#include <QWheelEvent>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
    constexpr double MIN_VIEW_HEIGHT = 0.1;
    constexpr double MAX_VIEW_HEIGHT = 100000.0;
    constexpr double MIN_ELEVATION = 5.0;
    constexpr double MAX_ELEVATION = 85.0;
    constexpr double ORBIT_DEGREES_PER_PIXEL = 0.5;
    constexpr double ZOOM_FACTOR_PER_NOTCH = 0.12;
    constexpr double WHEEL_UNITS_PER_NOTCH = 120.0;
    constexpr double FULL_TO_HALF = 0.5;
    constexpr double GRID_STEP_GROWTH_FACTOR = 2.0;
    constexpr int MAX_GRID_LINES_PER_AXIS = 300;
    constexpr int GRID_AXIS_DARKENING = 145;
}

Render::ViewportWidget::ViewportWidget(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
}

void Render::ViewportWidget::setGrid(const bool enabled, const double step) {
    if (!std::isfinite(step) || step <= 0.0) {
        return;
    }
    gridEnabled_ = enabled;
    gridStep_ = step;
    update();
}

void Render::ViewportWidget::setRenderColors(QColor background, QColor grid) {
    backgroundColor_ = std::move(background);
    gridColor_ = std::move(grid);
    update();
}

void Render::ViewportWidget::paintGL() {
    QPainter painter(this);
    if (!painter.isActive()) {
        return;
    }
    painter.fillRect(rect(), backgroundColor_);
    if (gridEnabled_) {
        painter.setRenderHint(QPainter::Antialiasing);
        drawGrid(painter, gridToScreen());
    }
}

QTransform Render::ViewportWidget::gridToScreen() const {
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

void Render::ViewportWidget::drawGrid(QPainter& painter, const QTransform& transform) const {
    bool invertible = false;
    const auto inverse = transform.inverted(&invertible);
    if (!invertible) {
        return;
    }
    const QRectF bounds = inverse.mapRect(QRectF(QPointF{}, size()));
    const double span = std::max(bounds.width(), bounds.height());
    if (!std::isfinite(span) || span <= 0.0) {
        return;
    }
    double step = gridStep_;
    while (span / step > MAX_GRID_LINES_PER_AXIS) {
        step *= GRID_STEP_GROWTH_FACTOR;
    }
    QVector<QLineF> lines;
    const auto appendLines = [&](const double minimum, const double maximum, const auto& lineAt) {
        const double first = std::ceil(minimum / step) * step;
        for (int i = 0; i <= MAX_GRID_LINES_PER_AXIS; ++i) {
            const double coordinate = first + i * step;
            if (!std::isfinite(coordinate) || coordinate > maximum) {
                break;
            }
            lines.append(transform.map(lineAt(coordinate)));
        }
    };
    appendLines(bounds.left(), bounds.right(), [&](const double x) {
        return QLineF(x, bounds.top(), x, bounds.bottom());
    });
    appendLines(bounds.top(), bounds.bottom(), [&](const double y) {
        return QLineF(bounds.left(), y, bounds.right(), y);
    });
    painter.setPen(gridColor_);
    painter.drawLines(lines);
    painter.setPen(gridColor_.darker(GRID_AXIS_DARKENING));
    painter.drawLine(transform.map(QLineF(0.0, bounds.top(), 0.0, bounds.bottom())));
    painter.drawLine(transform.map(QLineF(bounds.left(), 0.0, bounds.right(), 0.0)));
}

void Render::ViewportWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        panning_ = event->button() == Qt::MiddleButton;
        orbiting_ = event->button() == Qt::RightButton;
        lastMousePosition_ = event->position();
        event->accept();
        return;
    }
    QOpenGLWidget::mousePressEvent(event);
}

void Render::ViewportWidget::mouseMoveEvent(QMouseEvent *event) {
    const QPointF position = event->position();
    if (panning_) {
        bool invertible = false;
        const auto inverse = gridToScreen().inverted(&invertible);
        if (invertible) {
            center_ += inverse.map(lastMousePosition_) - inverse.map(position);
        }
    } else if (orbiting_) {
        const QPointF delta = position - lastMousePosition_;
        azimuth_ += delta.x() * ORBIT_DEGREES_PER_PIXEL;
        elevation_ = std::clamp(elevation_ + delta.y() * ORBIT_DEGREES_PER_PIXEL,
                                MIN_ELEVATION, MAX_ELEVATION);
    } else {
        QOpenGLWidget::mouseMoveEvent(event);
        return;
    }
    lastMousePosition_ = position;
    update();
    event->accept();
}

void Render::ViewportWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton || event->button() == Qt::RightButton) {
        if (event->button() == Qt::MiddleButton) {
            panning_ = false;
        } else {
            orbiting_ = false;
        }
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void Render::ViewportWidget::wheelEvent(QWheelEvent *event) {
    bool invertible = false;
    const auto before = gridToScreen().inverted(&invertible);
    if (!invertible) {
        QOpenGLWidget::wheelEvent(event);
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
