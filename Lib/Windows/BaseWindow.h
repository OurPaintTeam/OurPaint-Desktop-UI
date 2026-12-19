#ifndef OURPAINT_UI_BASEWINDOW_H
#define OURPAINT_UI_BASEWINDOW_H

#include "Chrome/FramelessWindow.h"

#include <QPointer>

#include <functional>

class QPropertyAnimation;
class QStackedWidget;
class QDragMoveEvent;

namespace UI {
    class BasePage;
    enum class WidgetName;
    enum class TextId;

    class BaseWindow : public FramelessWindow {
        Q_OBJECT

    public:
        void present(bool animateAppearance = true, std::function<void()> finished = {});

    signals:
        void projectFileDropped(const QString& path);

    protected:
        BaseWindow(WidgetName name, TextId title, QWidget *parent);
        void addPage(BasePage *page);
        void setCurrentPage(BasePage *page, bool fadeInAfterTransition = true,
                            std::function<void()> finished = {});
        void fadeInPage(BasePage *page, std::function<void()> finished);
        void animateWindowOpacity(qreal targetOpacity, std::function<void()> finished = {});
        bool isPageCurrent(const BasePage *page) const;
        IWindowChrome *windowChrome() const override;
        virtual bool acceptsProjectFileDrops() const;
        void dragEnterEvent(QDragEnterEvent *event) override;
        void dragMoveEvent(QDragMoveEvent *event) override;
        void dropEvent(QDropEvent *event) override;

    private:
        void finishPageTransition();

        QStackedWidget *pageStack_;
        QPointer<BasePage> pendingPage_;
        QPointer<QPropertyAnimation> windowOpacityAnimation_;
        bool hasBeenPresented_{false};
    };
}

#endif // OURPAINT_UI_BASEWINDOW_H
