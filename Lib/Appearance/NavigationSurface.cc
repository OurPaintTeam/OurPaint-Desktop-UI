#include "NavigationSurface.h"

#include <QPainter>
#include <QPainterPath>

#include "Metrics/GeometryMetrics.h"

void UI::Detail::NavigationSurface::paint(QPainter &painter) const {
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(fill);
    const auto inset = Metrics::Geometry::ONE_PIXEL;
    const QRectF bounds = QRect(QPoint(), extent).adjusted(0, 0, -inset, -inset);
    if (!topOnly) {
        painter.drawRoundedRect(bounds, radius, radius);
        return;
    }
    QPainterPath path;
    path.moveTo(bounds.left(), bounds.bottom());
    path.lineTo(bounds.left(), bounds.top() + radius);
    path.quadTo(bounds.left(), bounds.top(), bounds.left() + radius, bounds.top());
    path.lineTo(bounds.right() - radius, bounds.top());
    path.quadTo(bounds.right(), bounds.top(), bounds.right(), bounds.top() + radius);
    path.lineTo(bounds.right(), bounds.bottom());
    path.closeSubpath();
    painter.drawPath(path);
}

#ifndef OURPAINT_UI_EXPERIMENTAL_RHI
UI::Detail::NavigationLayer *UI::Detail::createNavigationLayer(QWidget *) { return nullptr; }
#endif
