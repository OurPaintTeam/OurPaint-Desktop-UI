#ifndef OURPAINT_UI_FRAMELESSBEHAVIOR_H
#define OURPAINT_UI_FRAMELESSBEHAVIOR_H

#include "IWindowChrome.h"

#include <QByteArray>
#include <QEvent>
#include <QObject>
#include <QPointer>
#include <QWidget>
#include <QWindow>

#include <functional>

namespace UI {
    class FramelessBehavior final : public QObject {
    public:
        enum class ResizeMode {
            System,
            Manual
        };

        explicit FramelessBehavior(QWidget *window, ResizeMode resizeMode, bool nativeFrame,
                                   int resizeBorder, QObject *parent = nullptr);

        void setChromeProvider(std::function<IWindowChrome *()> provider);
        void setMoveArea(QWidget *moveArea);
        void setMoveAreaFromChrome(bool enabled);
        void setResizeEnabled(bool enabled);
        bool isResizeEnabled() const;
        void refreshChrome();
        void handleShowEvent();
        void handleChangeEvent(QEvent *event);
        bool handleNativeEvent(const QByteArray& eventType, void *message, qintptr *result);
        void applyNativeWindowStyles() const;

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;

    private:
#ifdef Q_OS_LINUX
        QSizeF movePixelSize_;
#endif
        Qt::Edges resizeEdgesAt(const QPoint& position) const;
        void updateResizeCursor(const QPoint& position);
        void resizeFromGlobalPosition(const QPoint& position);
        bool handleMoveAreaEvent(QEvent *event);
        bool handleManualResizeEvent(QEvent *event);
        void installWindowHandleFilter();
        IWindowChrome *windowChrome() const;

        QPointer<QWidget> window_;
        QPointer<QWidget> moveArea_;
        QPointer<QWindow> windowHandle_;
        std::function<IWindowChrome *()> chromeProvider_;
        ResizeMode resizeMode_;
        int resizeBorder_{0};
        bool nativeFrame_{false};
        bool moveAreaFromChrome_{false};
        bool resizeEnabled_{true};
        bool resizing_{false};
        bool moving_{false};
#ifdef Q_OS_WIN
        bool maximizePressed_{false};
#endif
        Qt::Edges activeResizeEdges_;
        QPoint initialGlobalPosition_;
        QPoint moveOffset_;
        QRect initialGeometry_;
    };
}

#endif // OURPAINT_UI_FRAMELESSBEHAVIOR_H
