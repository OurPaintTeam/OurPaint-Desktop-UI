#include "FramelessWindow.h"

#include "../../Appearance/Metrics.h"
#include "FramelessBehavior.h"
#include "IWindowChrome.h"

#ifdef Q_OS_LINUX
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
#endif

namespace {
#ifdef OURPAINT_WASM
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window | Qt::FramelessWindowHint |
                                             Qt::WindowSystemMenuHint |
                                             Qt::WindowMinimizeButtonHint |
                                             Qt::WindowMaximizeButtonHint |
                                             Qt::WindowCloseButtonHint;
#else
#ifdef Q_OS_WIN
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window;
#else
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window | Qt::FramelessWindowHint;
#endif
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
#ifdef Q_OS_LINUX
    if (event->type() == QEvent::WindowStateChange) {
        updateWindowShape();
    }
#endif
}

#ifdef Q_OS_LINUX
void UI::FramelessWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    updateWindowShape();
}

void UI::FramelessWindow::updateWindowShape() {
    QWidget *content = centralWidget();
    if (!content) {
        return;
    }
    if (isMaximized() || isFullScreen()) {
        content->clearMask();
        return;
    }
    // Keep opaque child widgets off the antialiased edge. A window mask only controls input on Wayland.
    constexpr qint32 RADIUS = Metrics::WINDOW_CORNER_RADIUS;
    constexpr qint32 INSET = Metrics::ONE_PIXEL;
    QPainterPath inside;
    inside.addRoundedRect(QRectF(rect()).adjusted(INSET, INSET, -INSET, -INSET), RADIUS, RADIUS);
    QRegion clip(inside.toFillPolygon().toPolygon());
    clip += rect().adjusted(RADIUS, 0, -RADIUS, 0);
    clip += rect().adjusted(0, RADIUS, 0, -RADIUS);
    content->setMask(clip);
}

void UI::FramelessWindow::paintEvent(QPaintEvent *event) {
    QMainWindow::paintEvent(event);
    if (isMaximized() || isFullScreen()) {
        return;
    }
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().window());
    painter.drawRoundedRect(QRectF(rect()), Metrics::WINDOW_CORNER_RADIUS, Metrics::WINDOW_CORNER_RADIUS);
}
#endif

void UI::FramelessWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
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
