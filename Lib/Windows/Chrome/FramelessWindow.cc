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

#ifdef Q_OS_LINUX
    class WindowCornerOverlay final : public QWidget {
    public:
        explicit WindowCornerOverlay(QWidget *parent) : QWidget(parent) {
            setAttribute(Qt::WA_TransparentForMouseEvents);
        }

    protected:
        void resizeEvent(QResizeEvent *) override {
            // Limit repaints to four squares. Only the painter defines the curved edge.
            constexpr int RADIUS = UI::Metrics::WINDOW_CORNER_RADIUS;
            QRegion corners(rect());
            corners -= rect().adjusted(RADIUS, 0, -RADIUS, 0);
            corners -= rect().adjusted(0, RADIUS, 0, -RADIUS);
            setMask(corners);
        }

        void paintEvent(QPaintEvent *) override {
            // Clear the outside of the frame after the page and its title buttons have painted.
            constexpr int RADIUS = UI::Metrics::WINDOW_CORNER_RADIUS;
            // Snap the right and bottom edges to the backing store at fractional scale.
            const qreal scale = devicePixelRatioF();
            const QRectF frame(QPointF(), QSizeF(size() * scale) / scale);
            QPainterPath outside;
            outside.addRect(frame);
            outside.addRoundedRect(frame, RADIUS, RADIUS);
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            painter.setCompositionMode(QPainter::CompositionMode_Clear);
            painter.fillPath(outside, Qt::black);
        }
    };
#endif
}

UI::FramelessWindow::FramelessWindow(QWidget *parent) : QMainWindow(parent, WINDOW_FLAGS) {
#ifdef Q_OS_LINUX
    setAttribute(Qt::WA_TranslucentBackground);
    cornerOverlay_ = new WindowCornerOverlay(this);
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
        cornerOverlay_->setVisible(!isMaximized() && !isFullScreen());
    }
#endif
}

#ifdef Q_OS_LINUX
void UI::FramelessWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    cornerOverlay_->setGeometry(rect());
}

void UI::FramelessWindow::paintEvent(QPaintEvent *event) {
    QMainWindow::paintEvent(event);
    // Keep an opaque background behind the page during its fade-in.
    QPainter painter(this);
    painter.fillRect(rect(), palette().window());
}
#endif

void UI::FramelessWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
#ifdef Q_OS_LINUX
    cornerOverlay_->raise();
    cornerOverlay_->setVisible(!isMaximized() && !isFullScreen());
#endif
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
