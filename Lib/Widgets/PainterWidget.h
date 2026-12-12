#ifndef OURPAINT_DESKTOP_UI_PAINTERWIDGET_H
#define OURPAINT_DESKTOP_UI_PAINTERWIDGET_H

#include <QEvent>
#include <QTimer>
#include <QWidget>

class QOpenGLWindow;
class QVBoxLayout;
class QOpenGLWidget;

namespace UI {
    class PainterWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit PainterWidget(QWidget *parent = nullptr);
        void setQOpenGLRender(QOpenGLWidget *newWidget) const;
        void setQWindowRender(QWindow *renderWindow);

    private:
        QVBoxLayout *layout_{nullptr};
    };
} // namespace UI


#endif //OURPAINT_DESKTOP_UI_PAINTERWIDGET_H
