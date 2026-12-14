#ifndef OURPAINT_CORE_GEOMETRY_GEOMETRYTYPES_H
#define OURPAINT_CORE_GEOMETRY_GEOMETRYTYPES_H

#include <array>
#include <optional>

namespace Core {
    struct Point3 {
        double x{0.0};
        double y{0.0};
        double z{0.0};
    };

    struct Vector3 {
        double x{0.0};
        double y{0.0};
        double z{0.0};
    };

    struct PlaneCoordinates {
        double u{0.0};
        double v{0.0};
    };

    struct Segment3 {
        Point3 start;
        Point3 end;
    };

    struct ClipPlane {
        Vector3 normal;
        double offset{0.0};
    };

    class PlaneFrame final {
    public:
        PlaneFrame() = default;
        PlaneFrame(Point3 origin, Vector3 axisU, Vector3 axisV, Vector3 normal);

        Point3 pointAt(double u, double v) const;
        PlaneCoordinates coordinatesOf(Point3 point) const;
        Point3 project(Point3 point) const;
        std::optional<Point3> intersectRay(Point3 rayOrigin, Vector3 rayDirection) const;

        constexpr Point3 origin() const { return origin_; }
        constexpr Vector3 axisU() const { return axisU_; }
        constexpr Vector3 axisV() const { return axisV_; }
        constexpr Vector3 normal() const { return normal_; }

    private:
        Point3 origin_{};
        Vector3 axisU_{1.0, 0.0, 0.0};
        Vector3 axisV_{0.0, 1.0, 0.0};
        Vector3 normal_{0.0, 0.0, 1.0};
    };

    class ClipVolume final {
    public:
        explicit ClipVolume(std::array<ClipPlane, 6> planes);

        bool contains(Point3 point) const;
        std::optional<Segment3> clip(Segment3 segment) const;

    private:
        std::array<ClipPlane, 6> planes_;
    };

    bool isFinite(Point3 point);
    double dot(Vector3 left, Vector3 right);
    Vector3 subtract(Point3 left, Point3 right);
    Point3 add(Point3 point, Vector3 vector);
    Vector3 scale(Vector3 vector, double factor);
}

#endif // OURPAINT_CORE_GEOMETRY_GEOMETRYTYPES_H
