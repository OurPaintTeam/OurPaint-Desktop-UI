#ifndef OURPAINT_UI_BASEWINDOW_H
#define OURPAINT_UI_BASEWINDOW_H

#include "Chrome/FramelessWindow.h"

#include <QPointer>

class QParallelAnimationGroup;
class QStackedWidget;

namespace UI {
    class BasePage;
    enum class WidgetName;
    enum class TextId;

    class BaseWindow : public FramelessWindow {
        Q_OBJECT

    public:
        void present();

    signals:
        void projectFileDropped(const QString& path);

    protected:
        BaseWindow(WidgetName name, TextId title, QWidget *parent);
        void addPage(BasePage *page);
        void setCurrentPage(BasePage *page);
        bool isPageCurrent(const BasePage *page) const;
        IWindowChrome *windowChrome() const override;
        void dragEnterEvent(QDragEnterEvent *event) override;
        void dropEvent(QDropEvent *event) override;

    private:
        void finishPageTransition();

        QStackedWidget *pageStack_;
        QPointer<QParallelAnimationGroup> pageTransition_;
    };
}

#endif // OURPAINT_UI_BASEWINDOW_H
