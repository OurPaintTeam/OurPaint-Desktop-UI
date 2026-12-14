#include "Scene.h"

#include <algorithm>
#include <limits>
#include <utility>

const Core::PlaneFrame& Core::Scene::workPlane() const {
    return workPlane_;
}

std::span<const Core::PointEntity> Core::Scene::primaryPoints() const {
    return primaryPoints_;
}

std::span<const Core::PointEntity> Core::Scene::auxiliaryPoints() const {
    return auxiliaryPoints_;
}

std::span<const Core::LineEntity> Core::Scene::primaryLines() const {
    return primaryLines_;
}

std::span<const Core::LineEntity> Core::Scene::auxiliaryLines() const {
    return auxiliaryLines_;
}

Core::ElementId Core::Scene::addPoint(const Point3 position) {
    if (!isFinite(position)) {
        return INVALID_ELEMENT_ID;
    }

    const ElementId id = allocateId();
    if (id == INVALID_ELEMENT_ID) {
        return INVALID_ELEMENT_ID;
    }

    primaryPoints_.push_back({id, workPlane_.project(position), GeometryRole::Primary});
    advanceRevision();
    return id;
}

Core::ElementId Core::Scene::addLine(const Point3 start, const Point3 end) {
    if (!isFinite(start) || !isFinite(end) || nextElementId_ > std::numeric_limits<ElementId>::max() - 2) {
        return INVALID_ELEMENT_ID;
    }

    const ElementId id = allocateId();
    const ElementId startId = allocateId();
    const ElementId endId = allocateId();
    if (id == INVALID_ELEMENT_ID || startId == INVALID_ELEMENT_ID || endId == INVALID_ELEMENT_ID) {
        return INVALID_ELEMENT_ID;
    }

    primaryLines_.push_back({id, {startId, workPlane_.project(start)},
                             {endId, workPlane_.project(end)}, GeometryRole::Primary});
    advanceRevision();
    return id;
}

bool Core::Scene::toggleRole(const ElementId entityId) {
    if (entityId == INVALID_ELEMENT_ID) {
        return false;
    }

    const auto movePoint = [entityId](std::vector<PointEntity>& source,
                                      std::vector<PointEntity>& destination,
                                      const GeometryRole role) {
        const auto iterator = std::find_if(source.begin(), source.end(), [entityId](const PointEntity& point) {
            return point.id == entityId;
        });
        if (iterator == source.end()) {
            return false;
        }
        PointEntity entity = std::move(*iterator);
        source.erase(iterator);
        entity.role = role;
        destination.push_back(std::move(entity));
        return true;
    };

    const auto moveLine = [entityId](std::vector<LineEntity>& source,
                                     std::vector<LineEntity>& destination,
                                     const GeometryRole role) {
        const auto iterator = std::find_if(source.begin(), source.end(), [entityId](const LineEntity& line) {
            return line.id == entityId;
        });
        if (iterator == source.end()) {
            return false;
        }
        LineEntity entity = std::move(*iterator);
        source.erase(iterator);
        entity.role = role;
        destination.push_back(std::move(entity));
        return true;
    };

    bool changed = movePoint(primaryPoints_, auxiliaryPoints_, GeometryRole::Auxiliary);
    if (!changed) {
        changed = movePoint(auxiliaryPoints_, primaryPoints_, GeometryRole::Primary);
    }
    if (!changed) {
        changed = moveLine(primaryLines_, auxiliaryLines_, GeometryRole::Auxiliary);
    }
    if (!changed) {
        changed = moveLine(auxiliaryLines_, primaryLines_, GeometryRole::Primary);
    }
    if (changed) {
        advanceRevision();
    }
    return changed;
}

std::uint64_t Core::Scene::revision() const {
    return revision_;
}

Core::ElementId Core::Scene::allocateId() {
    if (nextElementId_ == INVALID_ELEMENT_ID || nextElementId_ == std::numeric_limits<ElementId>::max()) {
        return INVALID_ELEMENT_ID;
    }
    return nextElementId_++;
}

void Core::Scene::advanceRevision() {
    if (revision_ < std::numeric_limits<std::uint64_t>::max()) {
        ++revision_;
    }
}
