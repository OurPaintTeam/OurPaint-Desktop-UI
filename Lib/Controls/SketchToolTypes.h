#ifndef OURPAINT_UI_SKETCHTOOLTYPES_H
#define OURPAINT_UI_SKETCHTOOLTYPES_H

#include <QMetaType>
#include <QString>
#include <array>
#include <variant>
#include <optional>

namespace UI {
    enum class SettingsField;

    enum class PrimitiveType {
        Point,
        Line,
        ArcThroughThreePoints,
        ArcByRadius,
        ArcByDiameter,
        Ellipse,
        Nurbs,
        CircleByDiameter,
        CircleByRadius,
        CircleThroughThreePoints,
        CircleThroughTwoPoints,
        Polyline,
        CircleTangentToTwoLines,
        CircleTangentToThreeLines
    };

    enum class ConstraintType {
        Angle,
        Coincident,
        Collinear,
        Concentric,
        CurvatureG1,
        CurvatureG2,
        CurvatureG3,
        Distance,
        Diameter,
        Equal,
        Fixed,
        HorizontalDistance,
        Horizontal,
        Midpoint,
        Parallel,
        Perpendicular,
        Radius,
        Symmetric,
        Tangent,
        VerticalDistance,
        Vertical
    };

    enum class ConstraintOption {
        Coincident, Rays, Concentric, Collinear, Midpoint, Quadrants,
        Parallel, Perpendicular, Tangent, Horizontal, Vertical
    };

    inline constexpr std::array CONSTRAINT_OPTIONS{
        ConstraintOption::Coincident, ConstraintOption::Rays, ConstraintOption::Concentric,
        ConstraintOption::Collinear, ConstraintOption::Midpoint, ConstraintOption::Quadrants,
        ConstraintOption::Parallel, ConstraintOption::Perpendicular, ConstraintOption::Tangent,
        ConstraintOption::Horizontal, ConstraintOption::Vertical
    };

    enum class SketchToolType {
        Construction
    };

    enum class ToolStackPage {
        Sketching,
        Appearance,
        Constraints
    };

    using SketchAction = std::variant<PrimitiveType, ConstraintType, SketchToolType>;

    inline constexpr std::array PRIMITIVE_TYPES{
        PrimitiveType::Point, PrimitiveType::Line, PrimitiveType::ArcThroughThreePoints,
        PrimitiveType::ArcByRadius, PrimitiveType::ArcByDiameter, PrimitiveType::Ellipse,
        PrimitiveType::Nurbs, PrimitiveType::CircleByDiameter, PrimitiveType::CircleByRadius,
        PrimitiveType::CircleThroughThreePoints, PrimitiveType::CircleThroughTwoPoints,
        PrimitiveType::Polyline, PrimitiveType::CircleTangentToTwoLines,
        PrimitiveType::CircleTangentToThreeLines
    };

    inline constexpr std::array PRE_ORIENTATION_CONSTRAINT_TYPES{
        ConstraintType::Angle, ConstraintType::Coincident
    };

    inline constexpr std::array POST_ORIENTATION_CONSTRAINT_TYPES{
        ConstraintType::Parallel, ConstraintType::Perpendicular, ConstraintType::Tangent,
        ConstraintType::Equal, ConstraintType::Fixed, ConstraintType::Concentric,
        ConstraintType::Collinear, ConstraintType::Midpoint, ConstraintType::Symmetric
    };

    inline constexpr std::array DISTANCE_CONSTRAINT_TYPES{
        ConstraintType::Distance, ConstraintType::HorizontalDistance, ConstraintType::VerticalDistance,
        ConstraintType::Radius, ConstraintType::Diameter
    };

    inline constexpr std::array CURVATURE_CONSTRAINT_TYPES{
        ConstraintType::CurvatureG1, ConstraintType::CurvatureG2, ConstraintType::CurvatureG3
    };

    inline constexpr std::array ORIENTATION_CONSTRAINT_TYPES{
        ConstraintType::Horizontal, ConstraintType::Vertical
    };

    inline constexpr auto USER_CONSTRAINT_ORDER = []() {
        std::array<ConstraintType,
                   DISTANCE_CONSTRAINT_TYPES.size() + PRE_ORIENTATION_CONSTRAINT_TYPES.size() +
                       ORIENTATION_CONSTRAINT_TYPES.size() + POST_ORIENTATION_CONSTRAINT_TYPES.size() +
                       CURVATURE_CONSTRAINT_TYPES.size()> order{};
        std::size_t index = 0;
        for (const ConstraintType type : DISTANCE_CONSTRAINT_TYPES) {
            order[index++] = type;
        }
        for (const ConstraintType type : PRE_ORIENTATION_CONSTRAINT_TYPES) {
            order[index++] = type;
        }
        for (const ConstraintType type : ORIENTATION_CONSTRAINT_TYPES) {
            order[index++] = type;
        }
        for (const ConstraintType type : POST_ORIENTATION_CONSTRAINT_TYPES) {
            order[index++] = type;
        }
        for (const ConstraintType type : CURVATURE_CONSTRAINT_TYPES) {
            order[index++] = type;
        }
        return order;
    }();

    inline constexpr auto CONSTRAINT_TYPES = USER_CONSTRAINT_ORDER;
    static_assert(USER_CONSTRAINT_ORDER.size() == static_cast<std::size_t>(ConstraintType::Vertical) + 1);
    static_assert([] {
        std::array<bool, USER_CONSTRAINT_ORDER.size()> seen{};
        for (const auto type : USER_CONSTRAINT_ORDER) {
            const auto index = static_cast<std::size_t>(type);
            if (index >= seen.size() || seen[index]) {
                return false;
            }
            seen[index] = true;
        }
        return true;
    }());

    inline constexpr std::array SKETCH_TOOL_TYPES{SketchToolType::Construction};

    QString iconResourcePath(PrimitiveType type);
    QString iconResourcePath(ConstraintType type);
    QString videoResourcePath(ConstraintType type);
    QString iconResourcePath(ConstraintOption type);
    QString videoResourcePath(ConstraintOption type);
    QString displayName(ConstraintOption type);
    QString constraintOptionDescription(ConstraintOption type);
    QString objectNameFor(ConstraintOption type);
    SettingsField settingsFieldFor(ConstraintOption type);
    std::optional<ConstraintOption> constraintOptionFor(SettingsField field);
    QString iconResourcePath(SketchToolType type);
    bool isValidSketchAction(const SketchAction& action);
    QString displayName(PrimitiveType type);
    QString displayName(ConstraintType type);
    QString constraintDescription(ConstraintType type);
    QString displayName(SketchToolType type);
    QString objectNameFor(PrimitiveType type);
    QString objectNameFor(ConstraintType type);
    QString objectNameFor(SketchToolType type);
}

Q_DECLARE_METATYPE(UI::SketchAction)

#endif // OURPAINT_UI_SKETCHTOOLTYPES_H
