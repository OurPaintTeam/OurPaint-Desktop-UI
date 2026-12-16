#ifndef OURPAINT_UI_WORKSPACEWIDGET_H
#define OURPAINT_UI_WORKSPACEWIDGET_H

#include <QWidget>

class QPaintEvent;
#ifndef OURPAINT_WASM
class QOpenGLWidget;
#endif
class QVBoxLayout;
class QWindow;

namespace UI {
    class PainterWidget;

    class WorkspaceWidget final : public QWidget {
    public:
        explicit WorkspaceWidget(QWidget *parent = nullptr);
        QVBoxLayout *contentLayout() const;
        QVBoxLayout *controlsLayout() const;
        QVBoxLayout *headerLayout() const;
#ifndef OURPAINT_WASM
        void setQOpenGLRender(QOpenGLWidget *renderWidget);
#endif
        void setQWindowRender(QWindow *renderWindow);
        void clearRender();

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QVBoxLayout *contentLayout_{nullptr};
        QVBoxLayout *controlsLayout_{nullptr};
        QVBoxLayout *headerLayout_{nullptr};
        PainterWidget *painterWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_WORKSPACEWIDGET_H
