#ifndef OURPAINT_UI_RENDER_PAINTERWIDGET_H
#define OURPAINT_UI_RENDER_PAINTERWIDGET_H

#include <QPointer>
#include "../Widgets/ThemePanelWidget.h"

#ifndef OURPAINT_WASM
class QOpenGLWidget;
#endif
class QVBoxLayout;
class QWindow;

namespace UI {
    class PainterWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit PainterWidget(QWidget *parent = nullptr);

#ifndef OURPAINT_WASM
        // Installing a renderer transfers its ownership to this widget.
        void setQOpenGLRender(QOpenGLWidget *newWidget);
#endif
        void setQWindowRender(QWindow *renderWindow);
        void clearRender();

    private:
        QPointer<QWidget> renderWidget_;
        QPointer<QWindow> renderWindow_;
    };
}

#endif // OURPAINT_UI_RENDER_PAINTERWIDGET_H
