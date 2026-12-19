#ifndef OURPAINT_UI_WORKSPACEWIDGET_H
#define OURPAINT_UI_WORKSPACEWIDGET_H

#include <QWidget>

class QPaintEvent;
class QVBoxLayout;
class QWindow;

namespace UI {
    class RenderHostWidget;

    class WorkspaceWidget final : public QWidget {
    public:
        explicit WorkspaceWidget(QWidget *parent = nullptr);
        QVBoxLayout *contentLayout() const;
        QVBoxLayout *controlsLayout() const;
        QVBoxLayout *headerLayout() const;
        void setQWindowRender(QWindow *renderWindow);
        void setRenderVisible(bool visible);
        void clearRender();

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QVBoxLayout *contentLayout_{nullptr};
        QVBoxLayout *controlsLayout_{nullptr};
        QVBoxLayout *headerLayout_{nullptr};
        RenderHostWidget *renderHostWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_WORKSPACEWIDGET_H
