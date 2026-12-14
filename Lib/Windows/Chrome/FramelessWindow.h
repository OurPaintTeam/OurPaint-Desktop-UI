#ifndef OURPAINT_UI_FRAMELESSWINDOW_H
#define OURPAINT_UI_FRAMELESSWINDOW_H

#include <QMainWindow>

namespace UI {
    class IWindowChrome;

    class FramelessWindow : public QMainWindow {
        Q_OBJECT

    public:
        explicit FramelessWindow(QWidget *parent = nullptr);

    protected:
        void changeEvent(QEvent *event) override;
        void showEvent(QShowEvent *event) override;
        virtual IWindowChrome *windowChrome() const { return nullptr; }

    private:
        Qt::Edges resizeEdges(const QPoint& position) const;
#ifdef Q_OS_WIN
        bool nativeEvent(const QByteArray& eventType, void *message, qintptr *result) override;
        void applyNativeWindowStyles() const;
        bool maximizePressed_{false};
#else
        bool eventFilter(QObject *watched, QEvent *event) override;
#endif
    };
}

#endif // OURPAINT_UI_FRAMELESSWINDOW_H
