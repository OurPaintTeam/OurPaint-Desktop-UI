#ifndef OURPAINT_UI_IWINDOWCHROME_H
#define OURPAINT_UI_IWINDOWCHROME_H

#include <QPoint>

namespace UI {
    class IWindowChrome {
    public:
        enum class HitTest {
            None,
            Caption,
            Client,
            Maximize
        };

        virtual ~IWindowChrome() = default;

        virtual HitTest hitTest(const QPoint& posInWindow) const = 0;
        virtual void toggleMaximized() = 0;
        virtual void setMaximizeHovered(bool hovered) = 0;
        virtual void setMaximizedState(bool isMaximized) = 0;
    };
}

#endif // OURPAINT_UI_IWINDOWCHROME_H
