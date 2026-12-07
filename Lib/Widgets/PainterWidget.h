#ifndef OURPAINT_DESKTOP_UI_PAINTERWIDGET_H
#define OURPAINT_DESKTOP_UI_PAINTERWIDGET_H

#include <QEvent>
#include <QTimer>
#include <QWidget>

class QOpenGLWindow;
class QVBoxLayout;

namespace UI {
    class PainterWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit PainterWidget(QWidget *parent = nullptr);
        void setQOpenGL(QOpenGLWindow *renderWindow);
        void setQWindowRender(QWindow *renderWindow);

    private:
        QVBoxLayout *layout_{nullptr};
        QWidget *renderWidget_{nullptr};
    };
} // namespace UI


#endif //OURPAINT_DESKTOP_UI_PAINTERWIDGET_H
