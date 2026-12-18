#ifndef OURPAINT_UI_BASEPAGE_H
#define OURPAINT_UI_BASEPAGE_H

#include <QWidget>

class QVBoxLayout;
class QHBoxLayout;

namespace UI {
    class IWindowChrome;
    class WindowTitleBar;
    enum class WidgetName;

    class BasePage : public QWidget {
        Q_OBJECT

    public:
        IWindowChrome *windowChrome() const;

    protected:
        explicit BasePage(WidgetName name, QWidget *parent = nullptr);
        QVBoxLayout *centerLayout() const;
        void setWindowTitleBar(WindowTitleBar *titleBar);

    private:
        WindowTitleBar *titleBar_;
        QHBoxLayout *topBarLayout_;
        QVBoxLayout *centerLayout_;
    };
}

#endif // OURPAINT_UI_BASEPAGE_H
