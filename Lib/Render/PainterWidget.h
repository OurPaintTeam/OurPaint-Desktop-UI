#ifndef OURPAINT_UI_RENDER_PAINTERWIDGET_H
#define OURPAINT_UI_RENDER_PAINTERWIDGET_H

#include <QPointer>
#include "ThemePanelWidget.h"

class QOpenGLWidget;
class QVBoxLayout;
class QWindow;

namespace UI {
    class PainterWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit PainterWidget(QWidget *parent = nullptr);

        // Installing a renderer transfers its ownership to this widget.
        void setQOpenGLRender(QOpenGLWidget *newWidget);
        void setQWindowRender(QWindow *renderWindow);
        void clearRender();

    private:
        QPointer<QWidget> renderWidget_;
        QPointer<QWindow> renderWindow_;
    };
}

#endif // OURPAINT_UI_RENDER_PAINTERWIDGET_H
