#ifndef OURPAINT_PRIMITIVES_H
#define OURPAINT_PRIMITIVES_H

#include <QPointF>
#include <variant>
#include <vector>

namespace AppUI {
    struct Point {
        QPointF pos;
    };

    struct Line {
        QPointF start;
        QPointF end;
    };

    struct Circle {
        QPointF center;
        float radius;
    };

    struct Arc {
        QPointF start;
        QPointF end;
        QPointF radiusPoint; 
    };

    using Primitive = std::variant<Point, Line, Circle, Arc>;
}

#endif // OURPAINT_PRIMITIVES_H