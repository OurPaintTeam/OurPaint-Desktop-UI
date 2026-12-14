#include "FramelessWindow.h"

#include "IWindowChrome.h"

#include <QGuiApplication>
#include <QWindow>

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>

namespace {
    constexpr DWORD DWM_CORNER_PREFERENCE = 33;
    constexpr DWORD DWM_BORDER_COLOR = 34;
    constexpr DWORD DWM_CAPTION_COLOR = 35;

    int nativeResizeHit(const Qt::Edges edges) {
        if (edges & Qt::TopEdge) {
            if (edges & Qt::LeftEdge) {
                return HTTOPLEFT;
            }
            return edges & Qt::RightEdge ? HTTOPRIGHT : HTTOP;
        }
        if (edges & Qt::BottomEdge) {
            if (edges & Qt::LeftEdge) {
                return HTBOTTOMLEFT;
            }
            return edges & Qt::RightEdge ? HTBOTTOMRIGHT : HTBOTTOM;
        }
        return edges & Qt::LeftEdge ? HTLEFT : HTRIGHT;
    }
}

void UI::FramelessWindow::applyNativeWindowStyles() const {
    if (!windowHandle() || QGuiApplication::platformName() != QStringLiteral("windows")) {
        return;
    }
    const auto hwnd = reinterpret_cast<HWND>(winId());
    if (!hwnd) {
        return;
    }

    const LONG_PTR previous = GetWindowLongPtr(hwnd, GWL_STYLE);
    const LONG_PTR desired = (previous & ~WS_CAPTION) | WS_THICKFRAME | WS_MAXIMIZEBOX | WS_CLIPCHILDREN;
    if (previous != 0 && previous != desired && SetWindowLongPtr(hwnd, GWL_STYLE, desired)) {
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }

    // Older versions of Windows ignore these optional DWM attributes.
    const QColor caption = palette().color(QPalette::Window);
    const COLORREF captionColor = RGB(caption.red(), caption.green(), caption.blue());
    DwmSetWindowAttribute(hwnd, DWM_CAPTION_COLOR, &captionColor, sizeof(captionColor));
    const QColor border = palette().color(QPalette::Dark);
    const COLORREF borderColor = RGB(border.red(), border.green(), border.blue());
    DwmSetWindowAttribute(hwnd, DWM_BORDER_COLOR, &borderColor, sizeof(borderColor));
    const DWORD corners = isMaximized() ? 1 : 2;
    DwmSetWindowAttribute(hwnd, DWM_CORNER_PREFERENCE, &corners, sizeof(corners));
}

bool UI::FramelessWindow::nativeEvent(const QByteArray& eventType, void *message, qintptr *result) {
    const auto *msg = static_cast<const MSG *>(message);
    if (!msg || !result || eventType != "windows_generic_MSG") {
        return QMainWindow::nativeEvent(eventType, message, result);
    }

    switch (msg->message) {
    case WM_NCCALCSIZE:
        *result = 0;
        return true;
    case WM_GETMINMAXINFO: {
        auto *limits = reinterpret_cast<MINMAXINFO *>(msg->lParam);
        MONITORINFO screen{};
        screen.cbSize = sizeof(screen);
        if (!limits || !GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &screen)) {
            break;
        }
        const qreal scale = devicePixelRatioF();
        limits->ptMinTrackSize = {qRound(minimumWidth() * scale), qRound(minimumHeight() * scale)};
        limits->ptMaxPosition = {screen.rcWork.left - screen.rcMonitor.left, screen.rcWork.top - screen.rcMonitor.top};
        limits->ptMaxSize = {screen.rcWork.right - screen.rcWork.left, screen.rcWork.bottom - screen.rcWork.top};
        *result = 0;
        return true;
    }
    case WM_NCACTIVATE:
        *result = DefWindowProc(msg->hwnd, msg->message, msg->wParam, -1);
        return true;
    case WM_NCHITTEST: {
        POINT client{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
        if (!ScreenToClient(msg->hwnd, &client)) {
            break;
        }
        const qreal scale = devicePixelRatioF();
        const QPoint pos(qFloor(client.x / scale), qFloor(client.y / scale));
        if (const auto edges = resizeEdges(pos)) {
            *result = nativeResizeHit(edges);
            return true;
        }
        if (const auto *chrome = windowChrome()) {
            switch (chrome->hitTest(pos)) {
            case IWindowChrome::HitTest::Maximize:
                *result = HTMAXBUTTON;
                return true;
            case IWindowChrome::HitTest::Client:
                *result = HTCLIENT;
                return true;
            case IWindowChrome::HitTest::Caption:
                *result = HTCAPTION;
                return true;
            case IWindowChrome::HitTest::None:
                break;
            }
        }
        break;
    }
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        maximizePressed_ = msg->wParam == HTMAXBUTTON;
        if (maximizePressed_) {
            *result = 0;
            return true;
        }
        break;
    case WM_NCLBUTTONUP:
        if (maximizePressed_) {
            maximizePressed_ = false;
            if (auto *chrome = windowChrome(); chrome && msg->wParam == HTMAXBUTTON) {
                chrome->toggleMaximized();
            }
            *result = 0;
            return true;
        }
        break;
    case WM_NCMOUSEMOVE: {
        const bool hovered = msg->wParam == HTMAXBUTTON;
        if (auto *chrome = windowChrome()) {
            chrome->setMaximizeHovered(hovered);
        }
        if (hovered) {
            TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT, msg->hwnd, 0};
            TrackMouseEvent(&tracking);
        }
        break;
    }
    case WM_NCMOUSELEAVE:
    case WM_CANCELMODE:
    case WM_LBUTTONUP:
        maximizePressed_ = false;
        if (auto *chrome = windowChrome()) {
            chrome->setMaximizeHovered(false);
        }
        break;
    default:
        break;
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}
