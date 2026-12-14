#ifndef OURPAINT_CORE_SCENE_SCENE_H
#define OURPAINT_CORE_SCENE_SCENE_H

#include <Core/Geometry/GeometryTypes.h>

#include <cstdint>
#include <span>
#include <vector>

namespace Core {
    using ElementId = std::uint64_t;
    inline constexpr ElementId INVALID_ELEMENT_ID = 0;

    enum class GeometryRole {
        Primary,
        Auxiliary
    };

    struct PointEntity {
        ElementId id{INVALID_ELEMENT_ID};
        Point3 position;
        GeometryRole role{GeometryRole::Primary};
    };

    struct PointFeature {
        ElementId id{INVALID_ELEMENT_ID};
        Point3 position;
    };

    struct LineEntity {
        ElementId id{INVALID_ELEMENT_ID};
        PointFeature start;
        PointFeature end;
        GeometryRole role{GeometryRole::Primary};
    };

    class Scene final {
    public:
        Scene() = default;

        const PlaneFrame& workPlane() const;
        std::span<const PointEntity> primaryPoints() const;
        std::span<const PointEntity> auxiliaryPoints() const;
        std::span<const LineEntity> primaryLines() const;
        std::span<const LineEntity> auxiliaryLines() const;

        ElementId addPoint(Point3 position);
        ElementId addLine(Point3 start, Point3 end);
        bool toggleRole(ElementId entityId);

        std::uint64_t revision() const;

    private:
        ElementId allocateId();
        void advanceRevision();

        PlaneFrame workPlane_;
        std::vector<PointEntity> primaryPoints_;
        std::vector<PointEntity> auxiliaryPoints_;
        std::vector<LineEntity> primaryLines_;
        std::vector<LineEntity> auxiliaryLines_;
        ElementId nextElementId_{1};
        std::uint64_t revision_{0};
    };
}

#endif // OURPAINT_CORE_SCENE_SCENE_H
