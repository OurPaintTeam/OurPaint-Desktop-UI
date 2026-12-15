#include "FramelessWindow.h"

#include "../../Appearance/Metrics.h"
#include "IWindowChrome.h"

#include <QMouseEvent>
#include <QWindow>

namespace {
#ifdef Q_OS_WIN
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window;
#else
    constexpr Qt::WindowFlags WINDOW_FLAGS = Qt::Window | Qt::FramelessWindowHint;
#endif
}

UI::FramelessWindow::FramelessWindow(QWidget *parent) : QMainWindow(parent, WINDOW_FLAGS) {
    resize(Metrics::APPLICATION_WINDOW_DEFAULT_WIDTH, Metrics::APPLICATION_WINDOW_DEFAULT_HEIGHT);
}

Qt::Edges UI::FramelessWindow::resizeEdges(const QPoint& position) const {
    if (isMaximized() || isFullScreen()) {
        return {};
    }
    constexpr int BORDER = Metrics::WINDOW_RESIZE_BORDER;
    Qt::Edges edges;
    if (minimumWidth() < maximumWidth()) {
        if (position.x() < BORDER) {
            edges |= Qt::LeftEdge;
        } else if (position.x() >= width() - BORDER) {
            edges |= Qt::RightEdge;
        }
    }
    if (minimumHeight() < maximumHeight()) {
        if (position.y() < BORDER) {
            edges |= Qt::TopEdge;
        } else if (position.y() >= height() - BORDER) {
            edges |= Qt::BottomEdge;
        }
    }
    return edges;
}

#ifndef Q_OS_WIN
bool UI::FramelessWindow::eventFilter(QObject *watched, QEvent *event) {
    auto *handle = windowHandle();
    if (handle && watched == handle && event->type() == QEvent::MouseButtonPress) {
        const auto *mouse = static_cast<QMouseEvent *>(event);
        const auto edges = resizeEdges(mouse->position().toPoint());
        if (mouse->button() == Qt::LeftButton && edges && handle->startSystemResize(edges)) {
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}
#endif

void UI::FramelessWindow::changeEvent(QEvent *event) {
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::WindowStateChange) {
        if (auto *chrome = windowChrome()) {
            chrome->setMaximizedState(isMaximized());
        }
    }
#ifdef Q_OS_WIN
    if (isVisible() && (event->type() == QEvent::PaletteChange || event->type() == QEvent::WindowStateChange)) {
        applyNativeWindowStyles();
    }
#endif
}

void UI::FramelessWindow::showEvent(QShowEvent *event) {
    QMainWindow::showEvent(event);
#ifdef Q_OS_WIN
    applyNativeWindowStyles();
#else
    if (auto *handle = windowHandle()) {
        handle->installEventFilter(this);
    }
#endif
    if (auto *chrome = windowChrome()) {
        chrome->setMaximizedState(isMaximized());
    }
}
