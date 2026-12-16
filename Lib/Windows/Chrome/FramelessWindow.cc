#include "FramelessWindow.h"

#include "../../Appearance/Metrics.h"
#include "FramelessBehavior.h"
#include "IWindowChrome.h"

#include <QPainterPath>
#include <QRegion>
#include <QResizeEvent>

namespace {
#ifdef Q_OS_WIN
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window;
#else
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window | Qt::FramelessWindowHint;
#endif
}

UI::FramelessWindow::FramelessWindow(QWidget *parent) : QMainWindow(parent, WINDOW_FLAGS) {
#ifdef Q_OS_LINUX
    setAttribute(Qt::WA_TranslucentBackground);
#endif
    framelessBehavior_ = new FramelessBehavior(this, FramelessBehavior::ResizeMode::System,
                                               true, Metrics::WINDOW_RESIZE_BORDER, this);
    framelessBehavior_->setChromeProvider([this]() { return windowChrome(); });
    framelessBehavior_->setMoveAreaFromChrome(true);
    resize(Metrics::APPLICATION_WINDOW_DEFAULT_WIDTH, Metrics::APPLICATION_WINDOW_DEFAULT_HEIGHT);
}

void UI::FramelessWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    framelessBehavior_->handleChangeEvent(event);
    if (event && event->type() == QEvent::WindowStateChange) {
        updateWindowShape();
    }
}

void UI::FramelessWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    updateWindowShape();
}

void UI::FramelessWindow::updateWindowShape() {
#ifdef Q_OS_LINUX
    QWidget *surface = centralWidget();
    if (!surface) {
        return;
    }
    if (isMaximized() || isFullScreen() || surface->width() <= 0 || surface->height() <= 0) {
        surface->clearMask();
        return;
    }

    QPainterPath windowShape;
    windowShape.addRoundedRect(surface->rect(), Metrics::WINDOW_CORNER_RADIUS,
                               Metrics::WINDOW_CORNER_RADIUS);
    surface->setMask(QRegion(windowShape.toFillPolygon().toPolygon()));
#endif
}

void UI::FramelessWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
    updateWindowShape();
    framelessBehavior_->handleShowEvent();
}

bool UI::FramelessWindow::nativeEvent(const QByteArray& eventType, void *message, qintptr *result) {
    if (framelessBehavior_->handleNativeEvent(eventType, message, result)) {
        return true;
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}

void UI::FramelessWindow::refreshChrome() {
    framelessBehavior_->refreshChrome();
}
