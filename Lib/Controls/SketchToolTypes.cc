#include "SketchToolTypes.h"

#include <QCoreApplication>
#include <algorithm>
#include <array>
#include <cstddef>

#include "../Settings/SettingsData.h"

namespace {
    using UI::ConstraintType;
    using UI::ConstraintOption;
    using UI::SettingsField;
    using UI::PrimitiveType;
    using UI::SketchToolType;

    template <typename Type>
    struct ToolDefinition {
        Type type;
        const char *resourcePath;
        const char *objectName;
        const char *displayName;
    };

    struct ConstraintDefinition {
        ConstraintType type;
        const char *resourcePath;
        const char *objectName;
        const char *displayName;
        const char *videoResourcePath;
        const char *description;
    };

    constexpr std::array PRIMITIVES{
        ToolDefinition<PrimitiveType>{PrimitiveType::Point, ":/OurPaint/Icons/Primitives/Point.svg", "ui.tool.primitive.point", QT_TRANSLATE_NOOP("UI", "Point")},
        ToolDefinition<PrimitiveType>{PrimitiveType::Line, ":/OurPaint/Icons/Primitives/Line.svg", "ui.tool.primitive.line", QT_TRANSLATE_NOOP("UI", "Line")},
        ToolDefinition<PrimitiveType>{PrimitiveType::ArcThroughThreePoints, ":/OurPaint/Icons/Primitives/Arc3Points.svg", "ui.tool.primitive.arcThroughThreePoints", QT_TRANSLATE_NOOP("UI", "Arc through three points")},
        ToolDefinition<PrimitiveType>{PrimitiveType::ArcByRadius, ":/OurPaint/Icons/Primitives/ArcByRadius.svg", "ui.tool.primitive.arcByRadius", QT_TRANSLATE_NOOP("UI", "Arc by radius")},
        ToolDefinition<PrimitiveType>{PrimitiveType::ArcByDiameter, ":/OurPaint/Icons/Primitives/ArcDiameter.svg", "ui.tool.primitive.arcByDiameter", QT_TRANSLATE_NOOP("UI", "Arc by diameter")},
        ToolDefinition<PrimitiveType>{PrimitiveType::Ellipse, ":/OurPaint/Icons/Primitives/Ellipse.svg", "ui.tool.primitive.ellipse", QT_TRANSLATE_NOOP("UI", "Ellipse")},
        ToolDefinition<PrimitiveType>{PrimitiveType::Nurbs, ":/OurPaint/Icons/Primitives/Nurbs.svg", "ui.tool.primitive.nurbs", QT_TRANSLATE_NOOP("UI", "NURBS curve")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleByDiameter, ":/OurPaint/Icons/Primitives/CircleByDiameter.svg", "ui.tool.primitive.circleByDiameter", QT_TRANSLATE_NOOP("UI", "Circle by diameter")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleByRadius, ":/OurPaint/Icons/Primitives/CircleByRadius.svg", "ui.tool.primitive.circleByRadius", QT_TRANSLATE_NOOP("UI", "Circle by radius")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleThroughThreePoints, ":/OurPaint/Icons/Primitives/CircleByThreePoints.svg", "ui.tool.primitive.circleThroughThreePoints", QT_TRANSLATE_NOOP("UI", "Circle through three points")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleThroughTwoPoints, ":/OurPaint/Icons/Primitives/CircleByTwoPoints.svg", "ui.tool.primitive.circleThroughTwoPoints", QT_TRANSLATE_NOOP("UI", "Circle through two points")},
        ToolDefinition<PrimitiveType>{PrimitiveType::Polyline, ":/OurPaint/Icons/Primitives/Polyline.svg", "ui.tool.primitive.polyline", QT_TRANSLATE_NOOP("UI", "Polyline")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleTangentToTwoLines, ":/OurPaint/Icons/Primitives/CircleTangentTwoLines.svg", "ui.tool.primitive.circleTangentToTwoLines", QT_TRANSLATE_NOOP("UI", "Circle tangent to two lines")},
        ToolDefinition<PrimitiveType>{PrimitiveType::CircleTangentToThreeLines, ":/OurPaint/Icons/Primitives/CircleTangentThreeLines.svg", "ui.tool.primitive.circleTangentToThreeLines", QT_TRANSLATE_NOOP("UI", "Circle tangent to three lines")}
    };

    constexpr std::array CONSTRAINTS{
        ConstraintDefinition{ConstraintType::Angle, ":/OurPaint/Icons/Constraints/Angle.svg", "ui.tool.constraint.angle", QT_TRANSLATE_NOOP("UI", "Angle"),
            ":/OurPaint/Videos/Constraints/Angle.gif", QT_TRANSLATE_NOOP("UI", "Keep the angle between selected lines or edges fixed.")},
        ConstraintDefinition{ConstraintType::Coincident, ":/OurPaint/Icons/Constraints/Coincident.svg", "ui.tool.constraint.coincident", QT_TRANSLATE_NOOP("UI", "Coincident"),
            ":/OurPaint/Videos/Constraints/Coincident.gif", QT_TRANSLATE_NOOP("UI", "Keep selected points at the same position.")},
        ConstraintDefinition{ConstraintType::Collinear, ":/OurPaint/Icons/Constraints/Collinear.svg", "ui.tool.constraint.collinear", QT_TRANSLATE_NOOP("UI", "Collinear"),
            ":/OurPaint/Videos/Constraints/Collinear.gif", QT_TRANSLATE_NOOP("UI", "Keep selected points or segments on one straight line.")},
        ConstraintDefinition{ConstraintType::Concentric, ":/OurPaint/Icons/Constraints/Concentric.svg", "ui.tool.constraint.concentric", QT_TRANSLATE_NOOP("UI", "Concentric"),
            ":/OurPaint/Videos/Constraints/Concentric.gif", QT_TRANSLATE_NOOP("UI", "Keep selected circles or arcs centered at the same point.")},
        ConstraintDefinition{ConstraintType::CurvatureG1, ":/OurPaint/Icons/Constraints/CurvatureG1.svg", "ui.tool.constraint.curvatureG1", QT_TRANSLATE_NOOP("UI", "G1 continuity"),
            ":/OurPaint/Videos/Constraints/CurvatureG1.gif", QT_TRANSLATE_NOOP("UI", "Join curves with matching tangent direction.")},
        ConstraintDefinition{ConstraintType::CurvatureG2, ":/OurPaint/Icons/Constraints/CurvatureG2.svg", "ui.tool.constraint.curvatureG2", QT_TRANSLATE_NOOP("UI", "G2 continuity"),
            ":/OurPaint/Videos/Constraints/CurvatureG2.gif", QT_TRANSLATE_NOOP("UI", "Match tangent and curvature.")},
        ConstraintDefinition{ConstraintType::CurvatureG3, ":/OurPaint/Icons/Constraints/CurvatureG3.svg", "ui.tool.constraint.curvatureG3", QT_TRANSLATE_NOOP("UI", "G3 continuity"),
            ":/OurPaint/Videos/Constraints/CurvatureG3.gif", QT_TRANSLATE_NOOP("UI", "Join curves with matching curvature and curvature change.")},
        ConstraintDefinition{ConstraintType::Distance, ":/OurPaint/Icons/Constraints/Distance.svg", "ui.tool.constraint.distance", QT_TRANSLATE_NOOP("UI", "Distance"),
            ":/OurPaint/Videos/Constraints/Distance.gif", QT_TRANSLATE_NOOP("UI", "Set a fixed distance between selected geometry.")},
        ConstraintDefinition{ConstraintType::Diameter, ":/OurPaint/Icons/Constraints/Diameter.svg", "ui.tool.constraint.diameter", QT_TRANSLATE_NOOP("UI", "Diameter"),
            ":/OurPaint/Videos/Constraints/Diameter.gif", QT_TRANSLATE_NOOP("UI", "Set a fixed diameter for a circle or arc.")},
        ConstraintDefinition{ConstraintType::Equal, ":/OurPaint/Icons/Constraints/Equal.svg", "ui.tool.constraint.equal", QT_TRANSLATE_NOOP("UI", "Equal"),
            ":/OurPaint/Videos/Constraints/Equal.gif", QT_TRANSLATE_NOOP("UI", "Make supported dimensions of selected geometry equal.")},
        ConstraintDefinition{ConstraintType::Fixed, ":/OurPaint/Icons/Constraints/FixUnfix.svg", "ui.tool.constraint.fixed", QT_TRANSLATE_NOOP("UI", "Fixed"),
            ":/OurPaint/Videos/Constraints/Fixed.gif", QT_TRANSLATE_NOOP("UI", "Lock selected geometry in its current position and shape.")},
        ConstraintDefinition{ConstraintType::HorizontalDistance, ":/OurPaint/Icons/Constraints/HDistance.svg", "ui.tool.constraint.horizontalDistance", QT_TRANSLATE_NOOP("UI", "Horizontal distance"),
            ":/OurPaint/Videos/Constraints/HorizontalDistance.gif", QT_TRANSLATE_NOOP("UI", "Set the horizontal distance between selected points.")},
        ConstraintDefinition{ConstraintType::Horizontal, ":/OurPaint/Icons/Constraints/Horizontal.svg", "ui.tool.constraint.horizontal", QT_TRANSLATE_NOOP("UI", "Horizontal"),
            ":/OurPaint/Videos/Constraints/Horizontal.gif", QT_TRANSLATE_NOOP("UI", "Align selected points or segments horizontally.")},
        ConstraintDefinition{ConstraintType::Midpoint, ":/OurPaint/Icons/Constraints/Midpoint.svg", "ui.tool.constraint.midpoint", QT_TRANSLATE_NOOP("UI", "Midpoint"),
            ":/OurPaint/Videos/Constraints/Midpoint.gif", QT_TRANSLATE_NOOP("UI", "Keep a selected point at the midpoint of a segment.")},
        ConstraintDefinition{ConstraintType::Parallel, ":/OurPaint/Icons/Constraints/Parallel.svg", "ui.tool.constraint.parallel", QT_TRANSLATE_NOOP("UI", "Parallel"),
            ":/OurPaint/Videos/Constraints/Parallel.gif", QT_TRANSLATE_NOOP("UI", "Keep selected lines or segments parallel.")},
        ConstraintDefinition{ConstraintType::Perpendicular, ":/OurPaint/Icons/Constraints/Perpendicular.svg", "ui.tool.constraint.perpendicular", QT_TRANSLATE_NOOP("UI", "Perpendicular"),
            ":/OurPaint/Videos/Constraints/Perpendicular.gif", QT_TRANSLATE_NOOP("UI", "Keep selected lines or segments at a right angle.")},
        ConstraintDefinition{ConstraintType::Radius, ":/OurPaint/Icons/Constraints/Radius.svg", "ui.tool.constraint.radius", QT_TRANSLATE_NOOP("UI", "Radius"),
            ":/OurPaint/Videos/Constraints/Radius.gif", QT_TRANSLATE_NOOP("UI", "Set a fixed radius for a circle or arc.")},
        ConstraintDefinition{ConstraintType::Symmetric, ":/OurPaint/Icons/Constraints/Symmetric.svg", "ui.tool.constraint.symmetric", QT_TRANSLATE_NOOP("UI", "Symmetric"),
            ":/OurPaint/Videos/Constraints/Symmetric.gif", QT_TRANSLATE_NOOP("UI", "Keep selected geometry symmetric about an axis.")},
        ConstraintDefinition{ConstraintType::Tangent, ":/OurPaint/Icons/Constraints/Tangent.svg", "ui.tool.constraint.tangent", QT_TRANSLATE_NOOP("UI", "Tangent"),
            ":/OurPaint/Videos/Constraints/Tangent.gif", QT_TRANSLATE_NOOP("UI", "Keep connected curves or lines tangent.")},
        ConstraintDefinition{ConstraintType::VerticalDistance, ":/OurPaint/Icons/Constraints/VDistance.svg", "ui.tool.constraint.verticalDistance", QT_TRANSLATE_NOOP("UI", "Vertical distance"),
            ":/OurPaint/Videos/Constraints/VerticalDistance.gif", QT_TRANSLATE_NOOP("UI", "Set the vertical distance between selected points.")},
        ConstraintDefinition{ConstraintType::Vertical, ":/OurPaint/Icons/Constraints/Vertical.svg", "ui.tool.constraint.vertical", QT_TRANSLATE_NOOP("UI", "Vertical"),
            ":/OurPaint/Videos/Constraints/Vertical.gif", QT_TRANSLATE_NOOP("UI", "Align selected points or segments vertically.")}
    };

    struct ConstraintOptionDefinition {
        ConstraintOption type;
        SettingsField field;
        const char *key;
        const char *displayName;
    };

    constexpr std::array CONSTRAINT_OPTION_DEFINITIONS{
        ConstraintOptionDefinition{ConstraintOption::Coincident, SettingsField::CoincidentEnabled,
            "Coincident", QT_TRANSLATE_NOOP("UI", "Coincident")},
        ConstraintOptionDefinition{ConstraintOption::Rays, SettingsField::RaysEnabled,
            "Rays", QT_TRANSLATE_NOOP("UI", "Rays")},
        ConstraintOptionDefinition{ConstraintOption::Concentric, SettingsField::ConcentricEnabled,
            "Concentric", QT_TRANSLATE_NOOP("UI", "Concentric")},
        ConstraintOptionDefinition{ConstraintOption::Collinear, SettingsField::CollinearEnabled,
            "Collinear", QT_TRANSLATE_NOOP("UI", "Collinear")},
        ConstraintOptionDefinition{ConstraintOption::Midpoint, SettingsField::MidpointEnabled,
            "Midpoint", QT_TRANSLATE_NOOP("UI", "Midpoint")},
        ConstraintOptionDefinition{ConstraintOption::Quadrants, SettingsField::QuadrantsEnabled,
            "Quadrants", QT_TRANSLATE_NOOP("UI", "Quadrants")},
        ConstraintOptionDefinition{ConstraintOption::Parallel, SettingsField::ParallelEnabled,
            "Parallel", QT_TRANSLATE_NOOP("UI", "Parallel")},
        ConstraintOptionDefinition{ConstraintOption::Perpendicular, SettingsField::PerpendicularEnabled,
            "Perpendicular", QT_TRANSLATE_NOOP("UI", "Perpendicular")},
        ConstraintOptionDefinition{ConstraintOption::Tangent, SettingsField::TangentEnabled,
            "Tangent", QT_TRANSLATE_NOOP("UI", "Tangent")},
        ConstraintOptionDefinition{ConstraintOption::Horizontal, SettingsField::HorizontalEnabled,
            "Horizontal", QT_TRANSLATE_NOOP("UI", "Horizontal")},
        ConstraintOptionDefinition{ConstraintOption::Vertical, SettingsField::VerticalEnabled,
            "Vertical", QT_TRANSLATE_NOOP("UI", "Vertical")}
    };

    constexpr std::array SKETCH_TOOLS{
        ToolDefinition<SketchToolType>{SketchToolType::Construction, ":/OurPaint/Icons/Tools/Construction.svg", "ui.tool.sketch.construction", QT_TRANSLATE_NOOP("UI", "Construction")}
    };

    template <typename Type, typename Definition, std::size_t Size>
    const Definition *findDefinition(const Type type, const std::array<Definition, Size>& definitions) {
        const auto found = std::find_if(definitions.cbegin(), definitions.cend(), [type](const Definition& definition) {
            return definition.type == type;
        });
        return found == definitions.cend() ? nullptr : &*found;
    }

    template <typename Type, typename Definition, std::size_t Size>
    const Definition& definitionFor(const Type type, const std::array<Definition, Size>& definitions) {
        const Definition *definition = findDefinition(type, definitions);
        if (!definition) {
            qFatal("Unknown sketch tool type");
        }
        return *definition;
    }
}

bool UI::isValidSketchAction(const SketchAction& action) {
    if (const auto *primitive = std::get_if<PrimitiveType>(&action)) {
        return findDefinition(*primitive, PRIMITIVES) != nullptr;
    }
    if (const auto *constraint = std::get_if<ConstraintType>(&action)) {
        return findDefinition(*constraint, CONSTRAINTS) != nullptr;
    }
    const auto *tool = std::get_if<SketchToolType>(&action);
    return tool && findDefinition(*tool, SKETCH_TOOLS) != nullptr;
}

QString UI::iconResourcePath(const PrimitiveType type) {
    return QString::fromLatin1(definitionFor(type, PRIMITIVES).resourcePath);
}

QString UI::iconResourcePath(const ConstraintType type) {
    return QString::fromLatin1(definitionFor(type, CONSTRAINTS).resourcePath);
}

QString UI::videoResourcePath(const ConstraintType type) {
    return QString::fromLatin1(definitionFor(type, CONSTRAINTS).videoResourcePath);
}

QString UI::iconResourcePath(const ConstraintOption type) {
    return QStringLiteral(":/OurPaint/Icons/ConstraintOptions/%1.svg")
        .arg(QString::fromLatin1(definitionFor(type, CONSTRAINT_OPTION_DEFINITIONS).key));
}

QString UI::videoResourcePath(const ConstraintOption type) {
    return QStringLiteral(":/OurPaint/Videos/ConstraintOptions/%1.gif")
        .arg(QString::fromLatin1(definitionFor(type, CONSTRAINT_OPTION_DEFINITIONS).key));
}

QString UI::displayName(const ConstraintOption type) {
    return QCoreApplication::translate("UI", definitionFor(type, CONSTRAINT_OPTION_DEFINITIONS).displayName);
}

QString UI::constraintOptionDescription(const ConstraintOption) {
    return QCoreApplication::translate("UI", "Toggle whether this automatic constraint is available.");
}

QString UI::objectNameFor(const ConstraintOption type) {
    return QStringLiteral("ui.tool.constraintOption.%1")
        .arg(QString::fromLatin1(definitionFor(type, CONSTRAINT_OPTION_DEFINITIONS).key).toLower());
}

UI::SettingsField UI::settingsFieldFor(const ConstraintOption type) {
    return definitionFor(type, CONSTRAINT_OPTION_DEFINITIONS).field;
}

std::optional<UI::ConstraintOption> UI::constraintOptionFor(const SettingsField field) {
    for (const auto& definition : CONSTRAINT_OPTION_DEFINITIONS) {
        if (definition.field == field) {
            return definition.type;
        }
    }
    return std::nullopt;
}

QString UI::iconResourcePath(const SketchToolType type) {
    return QString::fromLatin1(definitionFor(type, SKETCH_TOOLS).resourcePath);
}

QString UI::displayName(const PrimitiveType type) {
    return QCoreApplication::translate("UI", definitionFor(type, PRIMITIVES).displayName);
}

QString UI::displayName(const ConstraintType type) {
    return QCoreApplication::translate("UI", definitionFor(type, CONSTRAINTS).displayName);
}

QString UI::constraintDescription(const ConstraintType type) {
    return QCoreApplication::translate("UI", definitionFor(type, CONSTRAINTS).description);
}

QString UI::displayName(const SketchToolType type) {
    return QCoreApplication::translate("UI", definitionFor(type, SKETCH_TOOLS).displayName);
}

QString UI::objectNameFor(const PrimitiveType type) {
    return QString::fromLatin1(definitionFor(type, PRIMITIVES).objectName);
}

QString UI::objectNameFor(const ConstraintType type) {
    return QString::fromLatin1(definitionFor(type, CONSTRAINTS).objectName);
}

QString UI::objectNameFor(const SketchToolType type) {
    return QString::fromLatin1(definitionFor(type, SKETCH_TOOLS).objectName);
}
