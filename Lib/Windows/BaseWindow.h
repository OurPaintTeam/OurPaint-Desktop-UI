#ifndef OURPAINT_UI_BASEWINDOW_H
#define OURPAINT_UI_BASEWINDOW_H

#ifdef OURPAINT_WASM
#include <QMainWindow>
#else
#include "Chrome/FramelessWindow.h"
#endif

#ifndef OURPAINT_WASM
#include <QPointer>

#include <functional>

class QPropertyAnimation;
class QStackedWidget;
#endif
#ifndef OURPAINT_WASM
class QDragMoveEvent;
#endif

namespace UI {
#ifndef OURPAINT_WASM
    class BasePage;
#endif
    enum class WidgetName;
    enum class TextId;

#ifdef OURPAINT_WASM
    class BaseWindow : public QMainWindow {
#else
    class BaseWindow : public FramelessWindow {
#endif
        Q_OBJECT

    public:
#ifdef OURPAINT_WASM
        void present();
#else
        void present(bool animateAppearance = true, std::function<void()> finished = {});
#endif

#ifndef OURPAINT_WASM
    signals:
        void projectFileDropped(const QString& path);
#endif

    protected:
        BaseWindow(WidgetName name, TextId title, QWidget *parent);
#ifndef OURPAINT_WASM
        void addPage(BasePage *page);
        void setCurrentPage(BasePage *page, bool fadeInAfterTransition = true,
                            std::function<void()> finished = {});
        void animateWindowOpacity(qreal targetOpacity, std::function<void()> finished = {});
        bool isPageCurrent(const BasePage *page) const;
        IWindowChrome *windowChrome() const override;
        void dragEnterEvent(QDragEnterEvent *event) override;
        void dragMoveEvent(QDragMoveEvent *event) override;
        void dropEvent(QDropEvent *event) override;
#endif

#ifndef OURPAINT_WASM
    private:
        void finishPageTransition();

        QStackedWidget *pageStack_;
        QPointer<BasePage> pendingPage_;
        QPointer<QPropertyAnimation> windowOpacityAnimation_;
        bool hasBeenPresented_{false};
#endif
    };
}

#endif // OURPAINT_UI_BASEWINDOW_H
