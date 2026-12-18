#include "FramelessWindow.h"

#include "../../Appearance/Metrics.h"
#include "FramelessBehavior.h"
#include "IWindowChrome.h"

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
    framelessBehavior_ = new FramelessBehavior(this, FramelessBehavior::ResizeMode::System,
                                               true, Metrics::WINDOW_RESIZE_BORDER, this);
    framelessBehavior_->setChromeProvider([this]() { return windowChrome(); });
    framelessBehavior_->setMoveAreaFromChrome(true);
    resize(Metrics::APPLICATION_WINDOW_DEFAULT_WIDTH, Metrics::APPLICATION_WINDOW_DEFAULT_HEIGHT);
}

void UI::FramelessWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    framelessBehavior_->handleChangeEvent(event);
}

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
