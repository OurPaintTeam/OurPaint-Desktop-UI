#include "GeometryTypes.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
    constexpr double PARALLEL_EPSILON = 1.0e-12;
}

Core::PlaneFrame::PlaneFrame(const Core::Point3 origin, const Core::Vector3 axisU,
                             const Core::Vector3 axisV, const Core::Vector3 normal)
    : origin_(origin), axisU_(axisU), axisV_(axisV), normal_(normal) {}

Core::Point3 Core::PlaneFrame::pointAt(const double u, const double v) const {
    return add(add(origin_, scale(axisU_, u)), scale(axisV_, v));
}

Core::PlaneCoordinates Core::PlaneFrame::coordinatesOf(const Point3 point) const {
    const Vector3 relative = subtract(point, origin_);
    return {dot(relative, axisU_), dot(relative, axisV_)};
}

Core::Point3 Core::PlaneFrame::project(const Point3 point) const {
    const PlaneCoordinates coordinates = coordinatesOf(point);
    return pointAt(coordinates.u, coordinates.v);
}

std::optional<Core::Point3> Core::PlaneFrame::intersectRay(const Point3 rayOrigin,
                                                           const Vector3 rayDirection) const {
    const double denominator = dot(normal_, rayDirection);
    if (std::abs(denominator) <= PARALLEL_EPSILON) {
        return std::nullopt;
    }

    const double distance = dot(normal_, subtract(origin_, rayOrigin)) / denominator;
    if (distance < 0.0 || !std::isfinite(distance)) {
        return std::nullopt;
    }

    return add(rayOrigin, scale(rayDirection, distance));
}

Core::ClipVolume::ClipVolume(std::array<ClipPlane, 6> planes) : planes_(std::move(planes)) {}

bool Core::ClipVolume::contains(const Point3 point) const {
    for (const ClipPlane& plane : planes_) {
        if (dot(plane.normal, {point.x, point.y, point.z}) + plane.offset < 0.0) {
            return false;
        }
    }
    return true;
}

std::optional<Core::Segment3> Core::ClipVolume::clip(Segment3 segment) const {
    double startParameter = 0.0;
    double endParameter = 1.0;
    const Vector3 direction = subtract(segment.end, segment.start);

    for (const ClipPlane& plane : planes_) {
        const Vector3 startVector{segment.start.x, segment.start.y, segment.start.z};
        const double startDistance = dot(plane.normal, startVector) + plane.offset;
        const double denominator = dot(plane.normal, direction);

        if (std::abs(denominator) <= PARALLEL_EPSILON) {
            if (startDistance < 0.0) {
                return std::nullopt;
            }
            continue;
        }

        const double parameter = -startDistance / denominator;
        if (denominator > 0.0) {
            startParameter = std::max(startParameter, parameter);
        } else {
            endParameter = std::min(endParameter, parameter);
        }

        if (startParameter > endParameter) {
            return std::nullopt;
        }
    }

    const auto at = [&segment, &direction](const double parameter) {
        return add(segment.start, scale(direction, parameter));
    };
    return Segment3{at(startParameter), at(endParameter)};
}

bool Core::isFinite(const Point3 point) {
    return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
}

double Core::dot(const Vector3 left, const Vector3 right) {
    return left.x * right.x + left.y * right.y + left.z * right.z;
}

Core::Vector3 Core::subtract(const Point3 left, const Point3 right) {
    return {left.x - right.x, left.y - right.y, left.z - right.z};
}

Core::Point3 Core::add(const Point3 point, const Vector3 vector) {
    return {point.x + vector.x, point.y + vector.y, point.z + vector.z};
}

Core::Vector3 Core::scale(const Vector3 vector, const double factor) {
    return {vector.x * factor, vector.y * factor, vector.z * factor};
}
