// Keep Qt and Windows SDK headers in their required order.
// clang-format off
#include "FramelessBehavior.h"

#include <QGuiApplication>
#include <QWindow>

#include <windows.h>
#include <windowsx.h>
#include <dwmapi.h>
// clang-format on

namespace {
constexpr DWORD DWM_CORNER_PREFERENCE = 33;
constexpr DWORD DWM_BORDER_COLOR = 34;
constexpr DWORD DWM_CAPTION_COLOR = 35;

bool removeNativeTitleBar(HWND hwnd) {
    if (IsZoomed(hwnd) || IsIconic(hwnd) || !(GetWindowLongPtr(hwnd, GWL_STYLE) & WS_THICKFRAME)) {
        return true;
    }
    RECT frame{};
    POINT origin{};
    if (!GetWindowRect(hwnd, &frame) || !ClientToScreen(hwnd, &origin) || origin.y < frame.top || origin.y >= frame.bottom) {
        return false;
    }
    if (origin.y == frame.top) {
        return true;
    }

    // Qt created the HWND with a caption. Keep the requested client size when removing it.
    return SetWindowPos(hwnd, nullptr, 0, 0, frame.right - frame.left, frame.bottom - origin.y, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}
}  // namespace

void UI::FramelessBehavior::applyNativeWindowStyles() const {
    if (!nativeFrame_ || !window_ || !window_->windowHandle() || QGuiApplication::platformName() != QStringLiteral("windows")) {
        return;
    }
    const auto hwnd = reinterpret_cast<HWND>(window_->winId());
    if (!hwnd) {
        return;
    }

    if (!removeNativeTitleBar(hwnd)) {
        qWarning("Could not apply the custom window frame.");
        return;
    }

    // Older versions of Windows ignore these optional DWM attributes.
    const QColor caption = window_->palette().color(QPalette::Window);
    const COLORREF captionColor = RGB(caption.red(), caption.green(), caption.blue());
    DwmSetWindowAttribute(hwnd, DWM_CAPTION_COLOR, &captionColor, sizeof(captionColor));
    const QColor border = window_->palette().color(QPalette::Dark);
    const COLORREF borderColor = RGB(border.red(), border.green(), border.blue());
    DwmSetWindowAttribute(hwnd, DWM_BORDER_COLOR, &borderColor, sizeof(borderColor));
    const DWORD corners = window_->isMaximized() ? 1 : 2;
    DwmSetWindowAttribute(hwnd, DWM_CORNER_PREFERENCE, &corners, sizeof(corners));
}

bool UI::FramelessBehavior::handleNativeEvent(const QByteArray &eventType, void *message, qintptr *result) {
    const auto *msg = static_cast<const MSG *>(message);
    if (!msg || !result || eventType != "windows_generic_MSG" || !window_) {
        return false;
    }

    switch (msg->message) {
        case WM_NCCALCSIZE: {
            if (!nativeFrame_ || !msg->wParam || !msg->lParam || !window_->isVisible() || !(GetWindowLongPtr(msg->hwnd, GWL_STYLE) & WS_THICKFRAME)) {
                break;
            }
            // Preserve the native resize frame on three sides. Only the title bar is custom.
            auto &client = reinterpret_cast<NCCALCSIZE_PARAMS *>(msg->lParam)->rgrc[0];
            const RECT frame = client;
            DefWindowProc(msg->hwnd, msg->message, msg->wParam, msg->lParam);
            // A maximized frame extends beyond the work area on all four sides.
            const LONG topInset = IsZoomed(msg->hwnd) ? frame.bottom - client.bottom : 0;
            client.top = frame.top + topInset;
            *result = 0;
            return true;
        }
        case WM_NCACTIVATE:
            if (nativeFrame_) {
                *result = DefWindowProc(msg->hwnd, msg->message, msg->wParam, -1);
                return true;
            }
            break;
        case WM_NCHITTEST: {
            POINT client{GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam)};
            RECT area{};
            if (!ScreenToClient(msg->hwnd, &client) || !GetClientRect(msg->hwnd, &area)) {
                break;
            }
            const qreal scale = window_->devicePixelRatioF();
            const QPoint pos(qFloor(client.x / scale), qFloor(client.y / scale));
            if (nativeFrame_) {
                const Qt::Edges edges = resizeEdgesAt(pos);
                if (edges & Qt::TopEdge) {
                    if (edges & Qt::LeftEdge) {
                        *result = HTTOPLEFT;
                    } else {
                        *result = edges & Qt::RightEdge ? HTTOPRIGHT : HTTOP;
                    }
                    return true;
                }
            }
            // Let Windows hit-test its own borders in physical pixels, including at fractional DPI.
            if (!PtInRect(&area, client)) {
                break;
            }
            IWindowChrome *chrome = windowChrome();
            if (!chrome) {
                break;
            }
            const IWindowChrome::HitTest hit = chrome->hitTest(pos);
            if (!nativeFrame_) {
                if (hit == IWindowChrome::HitTest::Client) {
                    *result = HTCLIENT;
                    return true;
                }
                break;
            }
            switch (hit) {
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
            break;
        }
        case WM_NCLBUTTONDOWN:
        case WM_NCLBUTTONDBLCLK:
            if (nativeFrame_) {
                maximizePressed_ = msg->wParam == HTMAXBUTTON;
                if (maximizePressed_) {
                    *result = 0;
                    return true;
                }
            }
            break;
        case WM_NCLBUTTONUP:
            if (nativeFrame_ && maximizePressed_) {
                maximizePressed_ = false;
                if (IWindowChrome *chrome = windowChrome(); chrome && msg->wParam == HTMAXBUTTON) {
                    chrome->toggleMaximized();
                }
                *result = 0;
                return true;
            }
            break;
        case WM_NCMOUSEMOVE:
            if (nativeFrame_) {
                const bool hovered = msg->wParam == HTMAXBUTTON;
                if (IWindowChrome *chrome = windowChrome()) {
                    chrome->setMaximizeHovered(hovered);
                }
                if (hovered) {
                    TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE | TME_NONCLIENT, msg->hwnd, 0};
                    TrackMouseEvent(&tracking);
                }
            }
            break;
        case WM_NCMOUSELEAVE:
        case WM_CANCELMODE:
        case WM_LBUTTONUP:
            maximizePressed_ = false;
            if (nativeFrame_) {
                if (IWindowChrome *chrome = windowChrome()) {
                    chrome->setMaximizeHovered(false);
                }
            }
            break;
        default:
            break;
    }
    return false;
}
