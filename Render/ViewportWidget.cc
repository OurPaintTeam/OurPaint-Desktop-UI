#include "ViewportWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <QVector3D>
#include <QVector4D>
#include <QVector>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace {
    constexpr double PI = 3.14159265358979323846;
    constexpr double MIN_VIEW_HEIGHT = 0.1;
    constexpr double MAX_VIEW_HEIGHT = 100000.0;
    constexpr double MIN_CAMERA_ELEVATION_DEGREES = 5.0;
    constexpr double MAX_CAMERA_ELEVATION_DEGREES = 85.0;
    constexpr double ORBIT_DEGREES_PER_PIXEL = 0.5;
    constexpr double ZOOM_FACTOR_PER_NOTCH = 0.12;
    constexpr double SELECTION_TOLERANCE_PIXELS = 8.0;
    constexpr double POINT_DIAMETER_PIXELS = 7.0;
    constexpr double SUB_ELEMENT_DIAMETER_PIXELS = 6.0;
    constexpr double PRIMARY_LINE_WIDTH = 2.0;
    constexpr double AUXILIARY_LINE_WIDTH = 1.8;
    constexpr double GRID_LINE_WIDTH = 1.0;
    constexpr double MAX_GRID_LINES_PER_AXIS = 300.0;
    constexpr double MINIMUM_CLIP_NORMAL_LENGTH = 1.0e-12;

    double degreesToRadians(const double degrees) {
        return degrees * PI / 180.0;
    }

    QVector3D toQVector3D(const Core::Point3 point) {
        return {static_cast<float>(point.x), static_cast<float>(point.y),
                static_cast<float>(point.z)};
    }

    Core::ClipPlane normalizedPlane(const double x, const double y, const double z,
                                    const double offset) {
        const double length = std::sqrt(x * x + y * y + z * z);
        if (!std::isfinite(length) || length <= MINIMUM_CLIP_NORMAL_LENGTH) {
            return {{0.0, 0.0, 0.0}, -1.0};
        }
        return {{x / length, y / length, z / length}, offset / length};
    }

    double squaredDistance(const QPointF left, const QPointF right) {
        const double x = left.x() - right.x();
        const double y = left.y() - right.y();
        return x * x + y * y;
    }

    double squaredDistanceToSegment(const QPointF point, const QPointF start,
                                    const QPointF end) {
        const double dx = end.x() - start.x();
        const double dy = end.y() - start.y();
        const double lengthSquared = dx * dx + dy * dy;
        if (lengthSquared <= std::numeric_limits<double>::epsilon()) {
            return squaredDistance(point, start);
        }

        const double projection = std::clamp(
            ((point.x() - start.x()) * dx + (point.y() - start.y()) * dy) / lengthSquared,
            0.0, 1.0);
        const QPointF nearest(start.x() + projection * dx, start.y() + projection * dy);
        return squaredDistance(point, nearest);
    }
}

Render::ViewportWidget::ViewportWidget(QWidget *parent) : QOpenGLWidget(parent) {
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
}

void Render::ViewportWidget::setScene(std::shared_ptr<const Core::Scene> scene) {
    scene_ = std::move(scene);
    pendingLineStart_.reset();
    previewPosition_.reset();
    update();
}

void Render::ViewportWidget::setInteractionTool(const InteractionTool tool) {
    if (interactionTool_ == tool) {
        return;
    }
    interactionTool_ = tool;
    pendingLineStart_.reset();
    previewPosition_.reset();
    update();
}

void Render::ViewportWidget::setGrid(const bool enabled, const double step) {
    if (!std::isfinite(step) || step <= 0.0) {
        return;
    }
    gridEnabled_ = enabled;
    gridStep_ = step;
    update();
}

void Render::ViewportWidget::setConstraintRenderingEnabled(const bool enabled) {
    if (constraintRenderingEnabled_ == enabled) {
        return;
    }
    constraintRenderingEnabled_ = enabled;
    update();
}

void Render::ViewportWidget::setRenderColors(QColor background, QColor grid, QColor primary,
                                             QColor auxiliary, QColor subElement) {
    backgroundColor_ = std::move(background);
    gridColor_ = std::move(grid);
    primaryColor_ = std::move(primary);
    auxiliaryColor_ = std::move(auxiliary);
    subElementColor_ = std::move(subElement);
    update();
}

void Render::ViewportWidget::paintGL() {
    QPainter painter(this);
    if (!painter.isActive()) {
        return;
    }

    painter.fillRect(rect(), backgroundColor_);
    painter.setRenderHint(QPainter::Antialiasing);
    const Core::ClipVolume clipVolume = viewClipVolume();
    drawGrid(painter, clipVolume);
    drawScene(painter, clipVolume);

    if (pendingLineStart_ && previewPosition_) {
        const auto start = project(*pendingLineStart_);
        const auto end = project(*previewPosition_);
        if (start && end) {
            QPen previewPen(primaryColor_, PRIMARY_LINE_WIDTH, Qt::DashLine);
            painter.setPen(previewPen);
            painter.drawLine(*start, *end);
        }
    }
}

void Render::ViewportWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton) {
        panning_ = true;
        lastMousePosition_ = event->position().toPoint();
        event->accept();
        return;
    }
    if (event->button() == Qt::RightButton) {
        orbiting_ = true;
        lastMousePosition_ = event->position().toPoint();
        event->accept();
        return;
    }
    if (event->button() != Qt::LeftButton || !scene_) {
        QOpenGLWidget::mousePressEvent(event);
        return;
    }

    const QPointF screenPosition = event->position();
    const auto worldPosition = pointOnWorkPlane(screenPosition);
    switch (interactionTool_) {
    case InteractionTool::Point:
        if (worldPosition) {
            emit pointCreationRequested(*worldPosition);
        }
        break;
    case InteractionTool::Line:
        if (!worldPosition) {
            break;
        }
        if (!pendingLineStart_) {
            pendingLineStart_ = *worldPosition;
            previewPosition_ = *worldPosition;
        } else {
            emit lineCreationRequested(*pendingLineStart_, *worldPosition);
            pendingLineStart_.reset();
            previewPosition_.reset();
        }
        update();
        break;
    case InteractionTool::AuxiliaryToggle: {
        const auto entityId = hitTest(screenPosition);
        if (entityId) {
            emit auxiliaryToggleRequested(static_cast<quint64>(*entityId));
        }
        break;
    }
    case InteractionTool::Selection:
        break;
    }
    event->accept();
}

void Render::ViewportWidget::mouseMoveEvent(QMouseEvent *event) {
    const QPoint currentPosition = event->position().toPoint();
    if (panning_) {
        panBy(lastMousePosition_, currentPosition);
        lastMousePosition_ = currentPosition;
        update();
        event->accept();
        return;
    }
    if (orbiting_) {
        const QPoint delta = currentPosition - lastMousePosition_;
        cameraAzimuthDegrees_ += static_cast<double>(delta.x()) * ORBIT_DEGREES_PER_PIXEL;
        cameraElevationDegrees_ = std::clamp(
            cameraElevationDegrees_ + static_cast<double>(delta.y()) * ORBIT_DEGREES_PER_PIXEL,
            MIN_CAMERA_ELEVATION_DEGREES, MAX_CAMERA_ELEVATION_DEGREES);
        lastMousePosition_ = currentPosition;
        update();
        event->accept();
        return;
    }

    cursorPosition_ = event->position();
    if (pendingLineStart_) {
        previewPosition_ = pointOnWorkPlane(cursorPosition_);
        update();
    }
    QOpenGLWidget::mouseMoveEvent(event);
}

void Render::ViewportWidget::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::MiddleButton) {
        panning_ = false;
        event->accept();
        return;
    }
    if (event->button() == Qt::RightButton) {
        orbiting_ = false;
        event->accept();
        return;
    }
    QOpenGLWidget::mouseReleaseEvent(event);
}

void Render::ViewportWidget::wheelEvent(QWheelEvent *event) {
    if (!scene_) {
        QOpenGLWidget::wheelEvent(event);
        return;
    }

    const QPointF cursor = event->position();
    const auto beforeZoom = pointOnWorkPlane(cursor);
    const double notches = static_cast<double>(event->angleDelta().y()) / 120.0;
    const double zoomFactor = std::exp(-notches * ZOOM_FACTOR_PER_NOTCH);
    viewHeight_ = std::clamp(viewHeight_ * zoomFactor, MIN_VIEW_HEIGHT, MAX_VIEW_HEIGHT);
    const auto afterZoom = pointOnWorkPlane(cursor);
    if (beforeZoom && afterZoom) {
        const Core::Vector3 correction = Core::subtract(*beforeZoom, *afterZoom);
        cameraTarget_ = Core::add(cameraTarget_, correction);
    }
    update();
    event->accept();
}

void Render::ViewportWidget::leaveEvent(QEvent *event) {
    cursorPosition_ = QPointF(-1.0, -1.0);
    if (pendingLineStart_) {
        previewPosition_.reset();
        update();
    }
    QOpenGLWidget::leaveEvent(event);
}

QMatrix4x4 Render::ViewportWidget::viewProjection() const {
    const double azimuth = degreesToRadians(cameraAzimuthDegrees_);
    const double elevation = degreesToRadians(cameraElevationDegrees_);
    const double horizontalDistance = cameraDistance_ * std::cos(elevation);
    const Core::Point3 cameraPosition{
        cameraTarget_.x + horizontalDistance * std::cos(azimuth),
        cameraTarget_.y + horizontalDistance * std::sin(azimuth),
        cameraTarget_.z + cameraDistance_ * std::sin(elevation)};

    QMatrix4x4 view;
    view.lookAt(toQVector3D(cameraPosition), toQVector3D(cameraTarget_), QVector3D(0.0F, 0.0F, 1.0F));

    const double aspect = static_cast<double>(width()) / static_cast<double>(std::max(height(), 1));
    const double halfHeight = viewHeight_ / 2.0;
    const double halfWidth = halfHeight * aspect;
    QMatrix4x4 projection;
    projection.ortho(static_cast<float>(-halfWidth), static_cast<float>(halfWidth),
                     static_cast<float>(-halfHeight), static_cast<float>(halfHeight),
                     0.01F, static_cast<float>(cameraDistance_ * 10.0));
    return projection * view;
}

Core::ClipVolume Render::ViewportWidget::viewClipVolume() const {
    const QMatrix4x4 matrix = viewProjection();
    const auto planeFromRows = [&matrix](const int sign, const int axis) {
        const double x = static_cast<double>(matrix(3, 0)) + sign * static_cast<double>(matrix(axis, 0));
        const double y = static_cast<double>(matrix(3, 1)) + sign * static_cast<double>(matrix(axis, 1));
        const double z = static_cast<double>(matrix(3, 2)) + sign * static_cast<double>(matrix(axis, 2));
        const double offset = static_cast<double>(matrix(3, 3)) + sign * static_cast<double>(matrix(axis, 3));
        return normalizedPlane(x, y, z, offset);
    };

    return Core::ClipVolume({planeFromRows(1, 0), planeFromRows(-1, 0),
                             planeFromRows(1, 1), planeFromRows(-1, 1),
                             planeFromRows(1, 2), planeFromRows(-1, 2)});
}

std::optional<QPointF> Render::ViewportWidget::project(const Core::Point3 point) const {
    if (width() <= 0 || height() <= 0) {
        return std::nullopt;
    }

    const QVector4D clip = viewProjection() * QVector4D(
        static_cast<float>(point.x), static_cast<float>(point.y), static_cast<float>(point.z), 1.0F);
    if (std::abs(clip.w()) <= std::numeric_limits<float>::epsilon()) {
        return std::nullopt;
    }

    const double ndcX = static_cast<double>(clip.x() / clip.w());
    const double ndcY = static_cast<double>(clip.y() / clip.w());
    return QPointF((ndcX + 1.0) * static_cast<double>(width()) / 2.0,
                   (1.0 - ndcY) * static_cast<double>(height()) / 2.0);
}

std::optional<Core::Point3> Render::ViewportWidget::pointOnWorkPlane(const QPointF screenPoint) const {
    if (!scene_ || width() <= 0 || height() <= 0) {
        return std::nullopt;
    }

    bool invertible = false;
    const QMatrix4x4 inverse = viewProjection().inverted(&invertible);
    if (!invertible) {
        return std::nullopt;
    }

    const float ndcX = static_cast<float>(2.0 * screenPoint.x() / static_cast<double>(width()) - 1.0);
    const float ndcY = static_cast<float>(1.0 - 2.0 * screenPoint.y() / static_cast<double>(height()));
    QVector4D nearPoint = inverse * QVector4D(ndcX, ndcY, -1.0F, 1.0F);
    QVector4D farPoint = inverse * QVector4D(ndcX, ndcY, 1.0F, 1.0F);
    if (std::abs(nearPoint.w()) <= std::numeric_limits<float>::epsilon() ||
        std::abs(farPoint.w()) <= std::numeric_limits<float>::epsilon()) {
        return std::nullopt;
    }

    nearPoint /= nearPoint.w();
    farPoint /= farPoint.w();
    const Core::Point3 rayOrigin{nearPoint.x(), nearPoint.y(), nearPoint.z()};
    const Core::Point3 rayEnd{farPoint.x(), farPoint.y(), farPoint.z()};
    return scene_->workPlane().intersectRay(rayOrigin, Core::subtract(rayEnd, rayOrigin));
}

std::optional<Core::ElementId> Render::ViewportWidget::hitTest(const QPointF screenPoint) const {
    if (!scene_) {
        return std::nullopt;
    }

    const Core::ClipVolume clipVolume = viewClipVolume();
    const double toleranceSquared = SELECTION_TOLERANCE_PIXELS * SELECTION_TOLERANCE_PIXELS;
    double nearestDistanceSquared = toleranceSquared;
    std::optional<Core::ElementId> nearestEntity;

    const auto considerPoint = [&](const Core::Point3 point, const Core::ElementId ownerId) {
        if (!clipVolume.contains(point)) {
            return;
        }
        const auto projected = project(point);
        if (!projected) {
            return;
        }
        const double distanceSquared = squaredDistance(screenPoint, *projected);
        if (distanceSquared <= nearestDistanceSquared) {
            nearestDistanceSquared = distanceSquared;
            nearestEntity = ownerId;
        }
    };

    for (const Core::PointEntity& point : scene_->primaryPoints()) {
        considerPoint(point.position, point.id);
    }
    for (const Core::PointEntity& point : scene_->auxiliaryPoints()) {
        considerPoint(point.position, point.id);
    }

    const auto considerLine = [&](const Core::LineEntity& line) {
        const auto clipped = clipVolume.clip({line.start.position, line.end.position});
        if (!clipped) {
            return;
        }
        const auto start = project(clipped->start);
        const auto end = project(clipped->end);
        if (!start || !end) {
            return;
        }
        const double distanceSquared = squaredDistanceToSegment(screenPoint, *start, *end);
        if (distanceSquared <= nearestDistanceSquared) {
            nearestDistanceSquared = distanceSquared;
            nearestEntity = line.id;
        }
    };

    for (const Core::LineEntity& line : scene_->primaryLines()) {
        considerLine(line);
    }
    for (const Core::LineEntity& line : scene_->auxiliaryLines()) {
        considerLine(line);
    }
    return nearestEntity;
}

void Render::ViewportWidget::drawGrid(QPainter& painter,
                                      const Core::ClipVolume& clipVolume) const {
    if (!gridEnabled_ || !scene_ || gridStep_ <= 0.0) {
        return;
    }

    const Core::PlaneFrame& plane = scene_->workPlane();
    const std::array<QPointF, 4> corners{
        QPointF(0.0, 0.0), QPointF(static_cast<double>(width()), 0.0),
        QPointF(0.0, static_cast<double>(height())),
        QPointF(static_cast<double>(width()), static_cast<double>(height()))};
    double minU = std::numeric_limits<double>::max();
    double maxU = std::numeric_limits<double>::lowest();
    double minV = std::numeric_limits<double>::max();
    double maxV = std::numeric_limits<double>::lowest();
    for (const QPointF corner : corners) {
        const auto world = pointOnWorkPlane(corner);
        if (!world) {
            continue;
        }
        const Core::PlaneCoordinates coordinates = plane.coordinatesOf(*world);
        minU = std::min(minU, coordinates.u);
        maxU = std::max(maxU, coordinates.u);
        minV = std::min(minV, coordinates.v);
        maxV = std::max(maxV, coordinates.v);
    }
    if (!std::isfinite(minU) || !std::isfinite(maxU) ||
        !std::isfinite(minV) || !std::isfinite(maxV)) {
        return;
    }

    double effectiveStep = gridStep_;
    const double span = std::max(maxU - minU, maxV - minV);
    while (span / effectiveStep > MAX_GRID_LINES_PER_AXIS) {
        effectiveStep *= 2.0;
    }

    const double firstU = std::floor(minU / effectiveStep) * effectiveStep;
    const double firstV = std::floor(minV / effectiveStep) * effectiveStep;
    QVector<QLineF> lines;
    const auto screenLine = [&](const Core::Point3 start, const Core::Point3 end)
        -> std::optional<QLineF> {
        const auto clipped = clipVolume.clip({start, end});
        if (!clipped) {
            return std::nullopt;
        }
        const auto screenStart = project(clipped->start);
        const auto screenEnd = project(clipped->end);
        if (screenStart && screenEnd) {
            return QLineF(*screenStart, *screenEnd);
        }
        return std::nullopt;
    };

    for (double u = firstU; u <= maxU; u += effectiveStep) {
        const auto line = screenLine(plane.pointAt(u, minV), plane.pointAt(u, maxV));
        if (line) {
            lines.append(*line);
        }
    }
    for (double v = firstV; v <= maxV; v += effectiveStep) {
        const auto line = screenLine(plane.pointAt(minU, v), plane.pointAt(maxU, v));
        if (line) {
            lines.append(*line);
        }
    }

    painter.setPen(QPen(gridColor_, GRID_LINE_WIDTH));
    painter.drawLines(lines);

    QVector<QLineF> axes;
    const auto uAxis = screenLine(plane.pointAt(0.0, minV), plane.pointAt(0.0, maxV));
    const auto vAxis = screenLine(plane.pointAt(minU, 0.0), plane.pointAt(maxU, 0.0));
    if (uAxis) {
        axes.append(*uAxis);
    }
    if (vAxis) {
        axes.append(*vAxis);
    }
    painter.setPen(QPen(gridColor_.darker(145), GRID_LINE_WIDTH));
    painter.drawLines(axes);
}

void Render::ViewportWidget::drawScene(QPainter& painter,
                                       const Core::ClipVolume& clipVolume) const {
    if (!scene_) {
        return;
    }

    drawLineBatch(painter, clipVolume, scene_->primaryLines(), primaryColor_,
                  Qt::SolidLine, PRIMARY_LINE_WIDTH);
    drawLineBatch(painter, clipVolume, scene_->auxiliaryLines(), auxiliaryColor_,
                  Qt::DashLine, AUXILIARY_LINE_WIDTH);

    const auto drawPoints = [this, &painter, &clipVolume](
                                const std::span<const Core::PointEntity> points,
                                const bool auxiliary) {
        painter.setPen(QPen(auxiliary ? auxiliaryColor_ : primaryColor_, 1.0));
        if (auxiliary) {
            painter.setBrush(Qt::NoBrush);
        } else {
            painter.setBrush(QBrush(primaryColor_));
        }
        const double diameter = POINT_DIAMETER_PIXELS;
        for (const Core::PointEntity& point : points) {
            if (!clipVolume.contains(point.position)) {
                continue;
            }
            const auto screen = project(point.position);
            if (!screen) {
                continue;
            }
            painter.drawEllipse(*screen, diameter / 2.0, diameter / 2.0);
        }
    };
    drawPoints(scene_->primaryPoints(), false);
    drawPoints(scene_->auxiliaryPoints(), true);

    const auto drawSubElements = [this, &painter, &clipVolume](
                                    const std::span<const Core::LineEntity> lines) {
        painter.setPen(QPen(subElementColor_, 1.0));
        painter.setBrush(QBrush(subElementColor_));
        const double diameter = SUB_ELEMENT_DIAMETER_PIXELS;
        for (const Core::LineEntity& line : lines) {
            for (const Core::PointFeature* feature : {&line.start, &line.end}) {
                if (!clipVolume.contains(feature->position)) {
                    continue;
                }
                const auto screen = project(feature->position);
                if (screen) {
                    painter.drawEllipse(*screen, diameter / 2.0, diameter / 2.0);
                }
            }
        }
    };
    drawSubElements(scene_->primaryLines());
    drawSubElements(scene_->auxiliaryLines());
}

void Render::ViewportWidget::drawLineBatch(QPainter& painter,
                                           const Core::ClipVolume& clipVolume,
                                           const std::span<const Core::LineEntity> lines,
                                           const QColor& color, const Qt::PenStyle style,
                                           const double width) const {
    QVector<QLineF> screenLines;
    screenLines.reserve(static_cast<qsizetype>(lines.size()));
    for (const Core::LineEntity& line : lines) {
        const auto clipped = clipVolume.clip({line.start.position, line.end.position});
        if (!clipped) {
            continue;
        }
        const auto start = project(clipped->start);
        const auto end = project(clipped->end);
        if (start && end) {
            screenLines.append(QLineF(*start, *end));
        }
    }
    painter.setPen(QPen(color, width, style));
    painter.drawLines(screenLines);
}

void Render::ViewportWidget::panBy(const QPoint previousPosition, const QPoint currentPosition) {
    const auto previousWorld = pointOnWorkPlane(previousPosition);
    const auto currentWorld = pointOnWorkPlane(currentPosition);
    if (!previousWorld || !currentWorld) {
        return;
    }
    cameraTarget_ = Core::add(cameraTarget_, Core::subtract(*previousWorld, *currentWorld));
}
