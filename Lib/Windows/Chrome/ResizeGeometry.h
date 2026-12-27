#pragma once

#include <QRect>

namespace UI::Detail {
inline QRect resizedGeometry(const QRect &initial, Qt::Edges edges, const QPoint &delta, const QSize &minimum, const QSize &maximum) {
    QRect geometry = initial;
    if (edges & Qt::LeftEdge) {
        const int nextWidth = qBound(minimum.width(), initial.width() - delta.x(), maximum.width());
        geometry.setX(initial.x() + initial.width() - nextWidth);
        geometry.setWidth(nextWidth);
    } else if (edges & Qt::RightEdge) {
        geometry.setWidth(qBound(minimum.width(), initial.width() + delta.x(), maximum.width()));
    }
    if (edges & Qt::TopEdge) {
        const int nextHeight = qBound(minimum.height(), initial.height() - delta.y(), maximum.height());
        geometry.setY(initial.y() + initial.height() - nextHeight);
        geometry.setHeight(nextHeight);
    } else if (edges & Qt::BottomEdge) {
        geometry.setHeight(qBound(minimum.height(), initial.height() + delta.y(), maximum.height()));
    }
    return geometry;
}
}  // namespace UI::Detail
