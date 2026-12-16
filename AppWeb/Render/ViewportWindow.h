#ifndef OURPAINT_APP_RENDER_VIEWPORTWINDOW_H
#define OURPAINT_APP_RENDER_VIEWPORTWINDOW_H

#include <QOpenGLWindow>

namespace Render {
    class ViewportWindow final : public QOpenGLWindow {
        Q_OBJECT

    public:
        explicit ViewportWindow(QWindow *parent = nullptr);

    protected:
        void paintGL() override;
    };
}

#endif // OURPAINT_APP_RENDER_VIEWPORTWINDOW_H
