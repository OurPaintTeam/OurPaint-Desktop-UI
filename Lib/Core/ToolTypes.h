#ifndef OURPAINT_DESKTOP_UI_TOOL_TYPES_H
#define OURPAINT_DESKTOP_UI_TOOL_TYPES_H

#include <QMetaType>

namespace UI {
    enum class ContainerType {
        Tools,
        Side
    };


    enum class PrimitiveType {
        Point,
        CubicBezier,

        Line,
        Polyline,
        InfiniteLine,
        LineSettings,

        CircleByRadius,
        CircleByDiameter,
        CircleByTwoPoints,
        CircleByThreePoints,
        CircleTangentTwoLines,
        CircleTangentThreeLines,

        ArcByRadius,
        ArcByDiameter,
        ArcThreePoints,
        ArcSettings
    };

    enum class ConstraintType {
        Coincident,
        Horizontal,
        Vertical,
        Parallel,
        Perpendicular,
        Tangent,
        Equal,
        Fix,
        Concentric,
        Collinear,
        Midpoint,
        Symmetric,
        Distance,
        VDistance,
        HDistance,
        Angle,
        Curvature
    };

    enum class ToolsType {
        None,
        Size,
        Construction
    };

    enum class SolverType {
        ML,
        LM,
        DOGLEG,
        NG,
    };
} // namespace UI

Q_DECLARE_METATYPE(UI::PrimitiveType)

#endif //OURPAINT_DESKTOP_UI_TOOL_TYPES_H
