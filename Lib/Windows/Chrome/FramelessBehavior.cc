#include "FramelessBehavior.h"

#include <QApplication>
#include <QChildEvent>
#include <QCoreApplication>
#include <QCursor>
#include <QEvent>
#include <QMouseEvent>
#include <QTimer>
#include <QWindow>

#include <utility>

namespace {
    constexpr int CHILD_WIDGET_TRACKING_DELAY_MS = 0;

    void enableMouseTrackingRecursively(QWidget *widget) {
        if (!widget) {
            return;
        }
        widget->setMouseTracking(true);
        const auto children = widget->children();
        for (QObject *child : children) {
            if (QWidget *childWidget = qobject_cast<QWidget *>(child)) {
                enableMouseTrackingRecursively(childWidget);
            }
        }
    }
}

UI::FramelessBehavior::FramelessBehavior(QWidget *window, const ResizeMode resizeMode,
                                         const bool nativeFrame, const int resizeBorder, QObject *parent)
    : QObject(parent), window_(window), resizeMode_(resizeMode), resizeBorder_(resizeBorder),
      nativeFrame_(nativeFrame) {
    if (QCoreApplication *application = QCoreApplication::instance()) {
        application->installEventFilter(this);
    }
}

void UI::FramelessBehavior::setChromeProvider(std::function<IWindowChrome *()> provider) {
    chromeProvider_ = std::move(provider);
    refreshChrome();
}

void UI::FramelessBehavior::setMoveArea(QWidget *moveArea) {
    if (moveArea_ == moveArea) {
        return;
    }
    moveArea_ = moveArea;
    moving_ = false;
}

void UI::FramelessBehavior::setMoveAreaFromChrome(const bool enabled) {
    if (resizeMode_ == ResizeMode::Manual) {
        return;
    }
    moveAreaFromChrome_ = enabled;
    refreshChrome();
}

void UI::FramelessBehavior::setResizeEnabled(const bool enabled) {
    resizeEnabled_ = enabled;
    resizing_ = false;
    if (window_) {
        window_->unsetCursor();
    }
}

bool UI::FramelessBehavior::isResizeEnabled() const {
    return resizeEnabled_;
}

void UI::FramelessBehavior::refreshChrome() {
    IWindowChrome *chrome = windowChrome();
    if (chrome) {
        chrome->setMaximizedState(window_ && window_->isMaximized());
    }
    if (moveAreaFromChrome_) {
        setMoveArea(dynamic_cast<QWidget *>(chrome));
    }
}

void UI::FramelessBehavior::handleShowEvent() {
    refreshChrome();
    enableMouseTrackingRecursively(window_);
#ifdef Q_OS_WIN
    if (nativeFrame_) {
        applyNativeWindowStyles();
    }
#else
    static_cast<void>(nativeFrame_);
#endif
}

void UI::FramelessBehavior::handleChangeEvent(QEvent *event) {
    if (!event) {
        return;
    }
    if (event->type() == QEvent::WindowStateChange) {
        refreshChrome();
    }
#ifdef Q_OS_WIN
    if (nativeFrame_ && window_ && window_->isVisible() &&
        (event->type() == QEvent::PaletteChange || event->type() == QEvent::WindowStateChange)) {
        applyNativeWindowStyles();
    }
#endif
}

#ifndef Q_OS_WIN
bool UI::FramelessBehavior::handleNativeEvent(const QByteArray& eventType, void *message,
                                              qintptr *result) {
    static_cast<void>(eventType);
    static_cast<void>(message);
    static_cast<void>(result);
    return false;
}

void UI::FramelessBehavior::applyNativeWindowStyles() const {
}
#endif

bool UI::FramelessBehavior::eventFilter(QObject *watched, QEvent *event) {
    if (!window_ || !event) {
        return QObject::eventFilter(watched, event);
    }

    auto *watchedWidget = qobject_cast<QWidget *>(watched);
    const bool belongsToWindow = watchedWidget && watchedWidget->window() == window_;
    if (event->type() == QEvent::ChildAdded && belongsToWindow) {
        auto *childEvent = static_cast<QChildEvent *>(event);
        QPointer<QObject> childObject = childEvent->child();
        if (childObject) {
            QTimer::singleShot(CHILD_WIDGET_TRACKING_DELAY_MS, this, [this, childObject]() {
                QWidget *childWidget = qobject_cast<QWidget *>(childObject.data());
                if (childWidget && window_ && childWidget->window() == window_) {
                    enableMouseTrackingRecursively(childWidget);
                }
            });
        }
    }
    if (watched == moveArea_ && handleMoveAreaEvent(event)) {
        return true;
    }
    if (!belongsToWindow) {
        return QObject::eventFilter(watched, event);
    }

    const QPoint localPosition = event->type() == QEvent::Leave || event->type() == QEvent::Enter
                                     ? window_->mapFromGlobal(QCursor::pos())
                                     : (event->type() == QEvent::MouseMove ||
                                                event->type() == QEvent::MouseButtonPress ||
                                                event->type() == QEvent::MouseButtonRelease
                                            ? window_->mapFromGlobal(
                                                  static_cast<QMouseEvent *>(event)->globalPosition().toPoint())
                                            : QPoint());

    if (resizeMode_ == ResizeMode::Manual && handleManualResizeEvent(event, localPosition)) {
        return true;
    }
#ifndef Q_OS_WIN
    if (resizeMode_ == ResizeMode::System) {
        if (event->type() == QEvent::MouseMove || event->type() == QEvent::Enter) {
            updateResizeCursor(localPosition);
        } else if (event->type() == QEvent::Leave) {
            if (!window_->rect().contains(localPosition)) {
                window_->unsetCursor();
            }
        } else if (event->type() == QEvent::MouseButtonPress) {
            auto *mouse = static_cast<QMouseEvent *>(event);
            const Qt::Edges edges = resizeEdgesAt(localPosition);
            if (mouse->button() == Qt::LeftButton && edges) {
                if (QWindow *handle = window_->windowHandle();
                    handle && handle->startSystemResize(edges)) {
                    mouse->accept();
                    return true;
                }
            }
        }
    }
#endif
    return QObject::eventFilter(watched, event);
}

Qt::Edges UI::FramelessBehavior::resizeEdgesAt(const QPoint& position) const {
    if (!window_ || !resizeEnabled_ || window_->isMaximized() || window_->isFullScreen()) {
        return {};
    }
    Qt::Edges edges;
    if (window_->minimumWidth() < window_->maximumWidth()) {
        if (position.x() < resizeBorder_) {
            edges |= Qt::LeftEdge;
        } else if (position.x() >= window_->width() - resizeBorder_) {
            edges |= Qt::RightEdge;
        }
    }
    if (window_->minimumHeight() < window_->maximumHeight()) {
        if (position.y() < resizeBorder_) {
            edges |= Qt::TopEdge;
        } else if (position.y() >= window_->height() - resizeBorder_) {
            edges |= Qt::BottomEdge;
        }
    }
    return edges;
}

void UI::FramelessBehavior::updateResizeCursor(const QPoint& position) {
    if (!window_) {
        return;
    }
    const Qt::Edges edges = resizeEdgesAt(position);
    if ((edges & Qt::LeftEdge && edges & Qt::TopEdge) ||
        (edges & Qt::RightEdge && edges & Qt::BottomEdge)) {
        window_->setCursor(Qt::SizeFDiagCursor);
    } else if ((edges & Qt::RightEdge && edges & Qt::TopEdge) ||
               (edges & Qt::LeftEdge && edges & Qt::BottomEdge)) {
        window_->setCursor(Qt::SizeBDiagCursor);
    } else if (edges & (Qt::LeftEdge | Qt::RightEdge)) {
        window_->setCursor(Qt::SizeHorCursor);
    } else if (edges & (Qt::TopEdge | Qt::BottomEdge)) {
        window_->setCursor(Qt::SizeVerCursor);
    } else {
        window_->unsetCursor();
    }
}

void UI::FramelessBehavior::resizeFromGlobalPosition(const QPoint& position) {
    if (!window_) {
        return;
    }
    const QPoint delta = position - initialGlobalPosition_;
    QRect geometry = initialGeometry_;
    if (activeResizeEdges_ & Qt::LeftEdge) {
        const int nextWidth = qBound(window_->minimumWidth(), initialGeometry_.width() - delta.x(),
                                     window_->maximumWidth());
        geometry.setX(initialGeometry_.x() + initialGeometry_.width() - nextWidth);
        geometry.setWidth(nextWidth);
    } else if (activeResizeEdges_ & Qt::RightEdge) {
        geometry.setWidth(qBound(window_->minimumWidth(), initialGeometry_.width() + delta.x(),
                                 window_->maximumWidth()));
    }
    if (activeResizeEdges_ & Qt::TopEdge) {
        const int nextHeight = qBound(window_->minimumHeight(), initialGeometry_.height() - delta.y(),
                                      window_->maximumHeight());
        geometry.setY(initialGeometry_.y() + initialGeometry_.height() - nextHeight);
        geometry.setHeight(nextHeight);
    } else if (activeResizeEdges_ & Qt::BottomEdge) {
        geometry.setHeight(qBound(window_->minimumHeight(), initialGeometry_.height() + delta.y(),
                                  window_->maximumHeight()));
    }
    window_->setGeometry(geometry);
}

bool UI::FramelessBehavior::handleMoveAreaEvent(QEvent *event) {
    if (!event || !window_) {
        return false;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        if (QWindow *handle = window_->windowHandle(); handle && handle->startSystemMove()) {
            mouse->accept();
            return true;
        }
#ifdef Q_OS_LINUX
        return false;
#else
        moving_ = true;
        moveOffset_ = mouse->globalPosition().toPoint() - window_->frameGeometry().topLeft();
        mouse->accept();
        return true;
#endif
    }
    if (event->type() == QEvent::MouseMove && moving_) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        window_->move(mouse->globalPosition().toPoint() - moveOffset_);
        mouse->accept();
        return true;
    }
    if (event->type() == QEvent::MouseButtonRelease && moving_) {
        moving_ = false;
        event->accept();
        return true;
    }
    return false;
}

bool UI::FramelessBehavior::handleManualResizeEvent(QEvent *event, const QPoint& localPosition) {
    if (!event || !window_) {
        return false;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        activeResizeEdges_ = resizeEdgesAt(localPosition);
        if (!activeResizeEdges_) {
            return false;
        }
        if (QWindow *handle = window_->windowHandle(); handle && handle->startSystemResize(activeResizeEdges_)) {
            mouse->accept();
            return true;
        }
#ifdef Q_OS_LINUX
        return false;
#else
        resizing_ = true;
        initialGlobalPosition_ = mouse->globalPosition().toPoint();
        initialGeometry_ = window_->geometry();
        mouse->accept();
        return true;
#endif
    }
    if (event->type() == QEvent::MouseMove) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (resizing_) {
            resizeFromGlobalPosition(mouse->globalPosition().toPoint());
            mouse->accept();
            return true;
        }
        updateResizeCursor(localPosition);
    } else if (event->type() == QEvent::Enter) {
        updateResizeCursor(localPosition);
    } else if (event->type() == QEvent::MouseButtonRelease && resizing_) {
        resizing_ = false;
        event->accept();
        return true;
    } else if (event->type() == QEvent::Leave && !resizing_ &&
               !window_->rect().contains(localPosition)) {
        window_->unsetCursor();
    }
    return false;
}

UI::IWindowChrome *UI::FramelessBehavior::windowChrome() const {
    return chromeProvider_ ? chromeProvider_() : nullptr;
}
