#include "FramelessBehavior.h"

#include <QEnterEvent>
#include <QEvent>
#include <QMouseEvent>
#include <QScreen>
#include <QTimer>
#include <QWindow>

#include <utility>

UI::FramelessBehavior::FramelessBehavior(QWidget *window, const ResizeMode resizeMode,
                                         const bool nativeFrame, const int resizeBorder, QObject *parent)
    : QObject(parent), window_(window), resizeMode_(resizeMode), resizeBorder_(resizeBorder),
      nativeFrame_(nativeFrame) {
    if (window_) {
        window_->installEventFilter(this);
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
    if (moveArea_) {
        moveArea_->removeEventFilter(this);
    }
    moveArea_ = moveArea;
    moving_ = false;
    if (moveArea_) {
        moveArea_->installEventFilter(this);
    }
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
#ifdef Q_OS_WIN
    if (nativeFrame_) {
        applyNativeWindowStyles();
    }
#else
    static_cast<void>(nativeFrame_);
#ifndef OURPAINT_WASM
    installWindowHandleFilter();
#endif
#endif
}

void UI::FramelessBehavior::handleChangeEvent(QEvent *event) {
    if (!event) {
        return;
    }
    if (event->type() == QEvent::WindowStateChange) {
        refreshChrome();
#if !defined(Q_OS_WIN) && !defined(OURPAINT_WASM)
        if (window_ && resizeMode_ == ResizeMode::System) {
            window_->unsetCursor();
        }
#endif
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
    if (watched == moveArea_ && handleMoveAreaEvent(event)) {
        return true;
    }
    if (watched == window_ && resizeMode_ == ResizeMode::Manual && handleManualResizeEvent(event)) {
        return true;
    }
#if !defined(Q_OS_WIN) && !defined(OURPAINT_WASM)
    if (resizeMode_ == ResizeMode::System && windowHandle_ && watched == windowHandle_ && event) {
        switch (event->type()) {
        case QEvent::Enter:
            updateResizeCursor(static_cast<QEnterEvent *>(event)->position().toPoint());
            break;
        case QEvent::MouseMove:
        case QEvent::MouseButtonRelease: {
            const auto *mouse = static_cast<QMouseEvent *>(event);
            if (mouse->buttons() == Qt::NoButton) {
#ifdef Q_OS_LINUX
                movePixelSize_ = {};
#endif
                updateResizeCursor(mouse->position().toPoint());
            }
            break;
        }
        case QEvent::MouseButtonPress: {
#ifdef Q_OS_LINUX
            movePixelSize_ = {};
#endif
            const auto *mouse = static_cast<QMouseEvent *>(event);
            const Qt::Edges edges = resizeEdgesAt(mouse->position().toPoint());
            if (mouse->button() == Qt::LeftButton && edges && windowHandle_->startSystemResize(edges)) {
                return true;
            }
            break;
        }
        case QEvent::Leave:
        case QEvent::WindowDeactivate:
            if (window_) {
                window_->unsetCursor();
            }
            break;
        default:
            break;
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
    const Qt::Edges edges = window_->rect().contains(position) ? resizeEdgesAt(position) : Qt::Edges{};
    if (!edges && !window_->testAttribute(Qt::WA_SetCursor)) {
        return;
    }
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
#ifdef OURPAINT_WASM
    // The main app stays anchored to the browser canvas; utility panels use Manual mode.
    if (resizeMode_ != ResizeMode::Manual) {
        return false;
    }
#endif
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
#ifndef OURPAINT_WASM
#ifdef Q_OS_LINUX
        if (resizeMode_ == ResizeMode::System && !window_->isMaximized() && !window_->isFullScreen()) {
            movePixelSize_ = QSizeF(window_->size()) * window_->devicePixelRatioF();
        }
#endif
        if (QWindow *handle = window_->windowHandle(); handle && handle->startSystemMove()) {
            mouse->accept();
            return true;
        }
#endif
        moving_ = true;
        moveOffset_ = mouse->globalPosition().toPoint() - window_->frameGeometry().topLeft();
        mouse->accept();
        return true;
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

bool UI::FramelessBehavior::handleManualResizeEvent(QEvent *event) {
#ifdef OURPAINT_WASM
    static_cast<void>(event);
    return false;
#else
    if (!event || !window_) {
        return false;
    }
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() != Qt::LeftButton) {
            return false;
        }
        activeResizeEdges_ = resizeEdgesAt(mouse->position().toPoint());
        if (!activeResizeEdges_) {
            return false;
        }
        if (QWindow *handle = window_->windowHandle(); handle && handle->startSystemResize(activeResizeEdges_)) {
            mouse->accept();
            return true;
        }
        resizing_ = true;
        initialGlobalPosition_ = mouse->globalPosition().toPoint();
        initialGeometry_ = window_->geometry();
        mouse->accept();
        return true;
    }
    if (event->type() == QEvent::MouseMove) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (resizing_) {
            resizeFromGlobalPosition(mouse->globalPosition().toPoint());
            mouse->accept();
            return true;
        }
        updateResizeCursor(mouse->position().toPoint());
    } else if (event->type() == QEvent::MouseButtonRelease && resizing_) {
        resizing_ = false;
        event->accept();
        return true;
    } else if (event->type() == QEvent::Leave && !resizing_) {
        window_->unsetCursor();
    }
    return false;
#endif
}

void UI::FramelessBehavior::installWindowHandleFilter() {
#ifdef OURPAINT_WASM
    return;
#else
    if (!window_ || resizeMode_ != ResizeMode::System) {
        return;
    }
    QWindow *handle = window_->windowHandle();
    if (windowHandle_ == handle) {
        return;
    }
    if (windowHandle_) {
        windowHandle_->removeEventFilter(this);
#ifdef Q_OS_LINUX
        disconnect(windowHandle_, &QWindow::screenChanged, this, nullptr);
        movePixelSize_ = {};
#endif
    }
    windowHandle_ = handle;
    if (windowHandle_) {
        windowHandle_->installEventFilter(this);
#ifdef Q_OS_LINUX
        connect(windowHandle_, &QWindow::screenChanged, this, [this](QScreen *screen) {
            if (!screen || movePixelSize_.isEmpty()) {
                return;
            }
            // WSLg may configure a new size during a title-bar drag even at the same Qt scale.
            QTimer::singleShot(0, this, [this, pixels = movePixelSize_, target = QPointer<QScreen>(screen)]() {
                if (!target || !window_ || !windowHandle_ || windowHandle_->screen() != target ||
                    !window_->isVisible() || window_->isMaximized() || window_->isFullScreen() || window_->isMinimized()) {
                    return;
                }
                const QSize size = (pixels / windowHandle_->devicePixelRatio()).toSize()
                    .expandedTo(window_->minimumSize()).boundedTo(window_->maximumSize());
                if (window_->size() != size) {
                    window_->resize(size);
                }
            });
        });
#endif
    }
#endif
}

UI::IWindowChrome *UI::FramelessBehavior::windowChrome() const {
    return chromeProvider_ ? chromeProvider_() : nullptr;
}
