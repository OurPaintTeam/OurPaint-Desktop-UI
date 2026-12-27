#ifndef OURPAINT_UI_NAVIGATIONSURFACE_H
#define OURPAINT_UI_NAVIGATIONSURFACE_H

#include <QColor>
#include <QSize>

class QPainter;
class QWidget;

namespace UI::Detail {
// One logical command shared by the raster and optional RHI implementations.
struct NavigationSurface {
    QSize extent;
    QColor fill;
    int radius;
    bool topOnly;

    bool operator==(const NavigationSurface &) const = default;
    void paint(QPainter &painter) const;
};

class NavigationLayer {
public:
    virtual ~NavigationLayer() = default;
    virtual void synchronize(const NavigationSurface &surface) = 0;
    virtual bool active() const = 0;
};

NavigationLayer *createNavigationLayer(QWidget *owner);
}  // namespace UI::Detail
#endif
