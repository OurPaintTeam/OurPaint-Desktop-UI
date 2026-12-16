#include "ViewportWindow.h"

#include <Appearance/AppTheme.h>
#include <Controls/WidgetName.h>

#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QRect>
#include <QSurfaceFormat>

#include <cmath>

namespace {
    constexpr qreal GRID_SPACING = 32.0;
    constexpr qreal GRID_LINE_WIDTH = 1.0;
    constexpr qreal AXIS_LINE_WIDTH = 1.5;
    constexpr qint32 AXIS_DARKENING = 145;
    constexpr qreal CENTER_COORDINATE_DIVISOR = 2.0;
}

Render::ViewportWindow::ViewportWindow(QWindow *parent)
    : QOpenGLWindow(NoPartialUpdate, parent) {
    UI::assignObjectName(*this, QStringLiteral("app.render.webViewport"));

    QSurfaceFormat surfaceFormat;
    surfaceFormat.setRenderableType(QSurfaceFormat::OpenGLES);
    surfaceFormat.setVersion(3, 0);
    surfaceFormat.setProfile(QSurfaceFormat::NoProfile);
    setFormat(surfaceFormat);
}

void Render::ViewportWindow::paintGL() {
    const auto& palette = UI::AppTheme::currentPalette();
    const QRect bounds(QPoint(0, 0), size());
    const qreal centerX = static_cast<qreal>(bounds.width()) / CENTER_COORDINATE_DIVISOR;
    const qreal centerY = static_cast<qreal>(bounds.height()) / CENTER_COORDINATE_DIVISOR;
    const qint32 verticalLineCount = static_cast<qint32>(std::ceil(centerX / GRID_SPACING));
    const qint32 horizontalLineCount = static_cast<qint32>(std::ceil(centerY / GRID_SPACING));

    QPainter painter(this);
    painter.fillRect(bounds, palette.painterBackground);

    for (qint32 offset = -verticalLineCount; offset <= verticalLineCount; ++offset) {
        const qreal x = centerX + static_cast<qreal>(offset) * GRID_SPACING;
        const bool isAxis = offset == 0;
        painter.setPen(QPen(isAxis ? palette.gridLine.darker(AXIS_DARKENING) : palette.gridLine,
                            isAxis ? AXIS_LINE_WIDTH : GRID_LINE_WIDTH));
        painter.drawLine(QPointF(x, 0), QPointF(x, bounds.height()));
    }

    for (qint32 offset = -horizontalLineCount; offset <= horizontalLineCount; ++offset) {
        const qreal y = centerY + static_cast<qreal>(offset) * GRID_SPACING;
        const bool isAxis = offset == 0;
        painter.setPen(QPen(isAxis ? palette.gridLine.darker(AXIS_DARKENING) : palette.gridLine,
                            isAxis ? AXIS_LINE_WIDTH : GRID_LINE_WIDTH));
        painter.drawLine(QPointF(0, y), QPointF(bounds.width(), y));
    }
}
