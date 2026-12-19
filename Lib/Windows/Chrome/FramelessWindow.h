#ifndef OURPAINT_UI_FRAMELESSWINDOW_H
#define OURPAINT_UI_FRAMELESSWINDOW_H

#include <QMainWindow>

class QByteArray;

namespace UI {
    class FramelessBehavior;
    class IWindowChrome;

    class FramelessWindow : public QMainWindow {
        Q_OBJECT

    public:
        explicit FramelessWindow(QWidget *parent = nullptr);

    protected:
        void changeEvent(QEvent *event) override;
        void showEvent(QShowEvent *event) override;
#ifdef Q_OS_LINUX
        void resizeEvent(QResizeEvent *event) override;
        void paintEvent(QPaintEvent *event) override;
#endif
        bool nativeEvent(const QByteArray& eventType, void *message, qintptr *result) override;
        void refreshChrome();
        virtual IWindowChrome *windowChrome() const { return nullptr; }

    private:
#ifdef Q_OS_LINUX
        QWidget *cornerOverlay_{nullptr};
#endif
        FramelessBehavior *framelessBehavior_{nullptr};
    };
}

#endif // OURPAINT_UI_FRAMELESSWINDOW_H
