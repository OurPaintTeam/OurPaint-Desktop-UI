#include "FramelessWindow.h"

#include <qdir.h>
#include <qfontdatabase.h>

#include <QLayout>
#include <QPushButton>
#include <QTimer>

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QFileInfo>
#include <QLabel>
#include <QGraphicsDropShadowEffect>
#include <QColor>
#include <QUrl>

#include "TopBar.h"
#include <QShortcut>
#include <QKeySequence>

namespace {
    constexpr qint16 START_WIDTH = 960;
    constexpr qint16 START_HEIGHT = 540;
    constexpr qint16 MIN_WIDTH = 950;
    constexpr qint16 MIN_HEIGHT = 500;
}
#ifdef Q_OS_WIN

#include <dwmapi.h>
#include <windows.h>
#include <windowsx.h>

namespace {
    constexpr DWORD kDwmWindowCornerPreference = 33;
    constexpr DWORD kDwmBorderColor = 34;
    constexpr DWORD kDwmCaptionColor = 35;



    enum class WindowCornerPreference : DWORD { Default = 0, DoNotRound = 1, Round = 2, RoundSmall = 3 };


    UI::TopBar* findVisibleTopBar(QWidget *window) {
        if (!window) {
            return nullptr;
        }

        const auto topBars = window->findChildren<UI::TopBar*>();
        for (auto *topBar: topBars) {
            if (topBar && topBar->isVisible() && topBar->window() == window) {
                return topBar;
            }
        }

        return nullptr;
    }
} // namespace

#endif

#include <QApplication>
#include <QEvent>
#include <QFile>
#include <QMouseEvent>
#include <QScreen>
#include <QWindow>


bool UI::FramelessWindow::eventFilter(QObject *watched, QEvent *event) {
#ifdef Q_OS_LINUX
    if (event->type() == QEvent::MouseButtonPress && !isMaximized() && !isFullScreen()) {
        auto *widget = qobject_cast<QWidget*>(watched);
        auto *mouse = static_cast<QMouseEvent*>(event);
        if (widget && widget->window() == this && mouse->button() == Qt::LeftButton) {
            constexpr int borderWidth = 8;
            const QPoint pos = mapFromGlobal(mouse->globalPosition().toPoint());
            Qt::Edges edges;
            if (pos.x() < borderWidth) {
                edges |= Qt::LeftEdge;
            } else { if (pos.x() >= width() - borderWidth) {
                edges |= Qt::RightEdge;
            } }
            if (pos.y() < borderWidth) {
                edges |= Qt::TopEdge;
            } else { if (pos.y() >= height() - borderWidth) {
                edges |= Qt::BottomEdge;
            } }

            if (edges && windowHandle()->startSystemResize(edges)) {
                return true;
            }
        }
    }
#endif

#ifdef Q_OS_WIN
    if (event->type() == QEvent::Show) {
        if (auto *win = qobject_cast<QWindow*>(watched)) {
            if (win->metaObject()->indexOfSignal("frameReady()") != -1) {
                connect(win, SIGNAL(frameReady()), this, SLOT(onViewportFrameReady()), Qt::UniqueConnection);

                qDebug() << "[FramelessWindow] Successfully connected to frameReady of" << win->metaObject()->
                        className();
            }
        }
    }
#endif

    return QMainWindow::eventFilter(watched, event);
}


UI::FramelessWindow::FramelessWindow(QWidget *parent) : QMainWindow(parent) {
#ifdef Q_OS_WIN
    setWindowFlags(Qt::Window);
    // | Qt::CustomizeWindowHint | Qt::ExpandedClientAreaHint | Qt::NoTitleBarBackgroundHint
#else
    setWindowFlags(Qt::Window | Qt::CustomizeWindowHint | Qt::FramelessWindowHint);

    setAttribute(Qt::WA_TranslucentBackground);
#endif

    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_NoSystemBackground);
    qApp->installEventFilter(this);

    setObjectName(QStringLiteral("FramelessWindow"));
    setWindowTitle(tr("OurPaint"));
    setWindowIcon(QIcon(":/Assets/logo/logo2.ico"));

    const auto style = loadStyles({
        ":/Styles/app.qss", ":/Styles/buttons.qss",
        ":/Styles/menu.qss",
        ":/Styles/window.qss",
        ":/Styles/text.qss", ":/Styles/scroll.qss"
    });

    if (style.isEmpty()) {
        qWarning() << "No styles loaded!";
    } else {
        setStyleSheet(style);
    }

    initFonts();

    setAcceptDrops(true);

    auto* saveShortcut = new QShortcut(QKeySequence::Save, this);
    connect(saveShortcut, &QShortcut::activated, this, &FramelessWindow::saveRequested);

    auto* saveAllShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S), this);
    connect(saveAllShortcut, &QShortcut::activated, this, &FramelessWindow::saveAllRequested);

    setMinimumSize(MIN_WIDTH, MIN_HEIGHT);
    resize(START_WIDTH, START_HEIGHT);
}

#ifdef Q_OS_WIN
void UI::FramelessWindow::applyNativeWindowStyles() const {
    HWND hwnd = reinterpret_cast<HWND>(winId());

    const COLORREF captionColor = RGB(73, 72, 80);

    HRESULT result = DwmSetWindowAttribute(hwnd, kDwmCaptionColor, &captionColor, sizeof(captionColor));

    if (FAILED(result)) {
        qWarning() << "Failed to set caption color:" << Qt::hex << result;
    }

    const COLORREF borderColor = RGB(73, 72, 80);

    result = DwmSetWindowAttribute(hwnd, kDwmBorderColor, &borderColor, sizeof(borderColor));

    if (FAILED(result)) {
        qWarning() << "Failed to set border color:" << Qt::hex << result;
    }

    LONG_PTR style = GetWindowLongPtr(hwnd, GWL_STYLE);

    style &= ~WS_CAPTION;
    style |= WS_THICKFRAME | WS_MAXIMIZEBOX | WS_CLIPCHILDREN;

    SetWindowLongPtr(hwnd, GWL_STYLE, style);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

    DWORD cornerPref = isMaximized() ? 1 /* DoNotRound */ : 2 /* Round */;
    DwmSetWindowAttribute(hwnd, kDwmWindowCornerPreference, &cornerPref, sizeof(cornerPref));
}


void UI::FramelessWindow::onViewportFrameReady() {
    DwmFlush();
}

#endif

bool UI::FramelessWindow::nativeEvent(const QByteArray& eventType, void *message, qintptr *result) {
#ifdef Q_OS_WIN
    MSG *msg = static_cast<MSG*>(message);
    if (!msg) {
        return QMainWindow::nativeEvent(eventType, message, result);
    }

    switch (msg->message) {
        case WM_SIZE: {
            break;
        }
        case WM_NCCALCSIZE: {
            *result = 0;
            return true;
        }
        case WM_GETMINMAXINFO: {
            auto *mmi = reinterpret_cast<MINMAXINFO*>(msg->lParam);
            const qreal dpr = windowHandle() ? windowHandle()->devicePixelRatio() : 1.0;
            mmi->ptMinTrackSize.x = qRound(MIN_WIDTH * dpr);
            mmi->ptMinTrackSize.y = qRound(MIN_HEIGHT * dpr);

            DPR = dpr;

            MONITORINFO mi{sizeof(mi)};
            if (GetMonitorInfo(MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST), &mi)) {
                mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
            }

            *result = 0;
            return true;
        }
        case WM_NCACTIVATE: {
            auto res = DefWindowProc(msg->hwnd, msg->message, msg->wParam, -1);
            *result = res;
            return true;
        }

        case WM_NCHITTEST: {
            RECT wr;
            GetWindowRect(msg->hwnd, &wr);
            const LONG x = GET_X_LPARAM(msg->lParam);
            const LONG y = GET_Y_LPARAM(msg->lParam);
            const LONG border = 8;

            if (!isMaximized()) {
                const bool L = x < wr.left + border, R = x > wr.right - border;
                const bool T = y < wr.top + border, B = y > wr.bottom - border;
                if (T && L) {
                    *result = HTTOPLEFT;
                    return true;
                }
                if (T && R) {
                    *result = HTTOPRIGHT;
                    return true;
                }
                if (B && L) {
                    *result = HTBOTTOMLEFT;
                    return true;
                }
                if (B && R) {
                    *result = HTBOTTOMRIGHT;
                    return true;
                }
                if (L) {
                    *result = HTLEFT;
                    return true;
                }
                if (R) {
                    *result = HTRIGHT;
                    return true;
                }
                if (T) {
                    *result = HTTOP;
                    return true;
                }
                if (B) {
                    *result = HTBOTTOM;
                    return true;
                }
            }

            POINT pt{x, y};
            ScreenToClient(msg->hwnd, &pt);
            const qreal dpr = windowHandle()->devicePixelRatio();
            const QPoint posInWindow(qRound(pt.x / dpr), qRound(pt.y / dpr));

            if (auto *tb = findVisibleTopBar(this)) {
                const auto hit = tb->hitTestTopBar(posInWindow);
                switch (hit) {
                    case UI::TopBar::TopBarHit::Maximize:
                        *result = HTMAXBUTTON;
                        return true;
                    case UI::TopBar::TopBarHit::Client:
                        *result = HTCLIENT;
                        return true;
                    case UI::TopBar::TopBarHit::Caption:
                        *result = HTCAPTION;
                        return true;
                    case UI::TopBar::TopBarHit::None:
                        break;
                }
            }
            break;
        }
        case WM_NCLBUTTONUP: {
            if (msg->wParam == HTMAXBUTTON) {
                if (auto *tb = findVisibleTopBar(this)) {
                    if (auto *maxBtn = tb->maximizeButton()) {
                        maxBtn->click();
                    }
                }
                *result = 0;
                return true;
            }
            break;
        }

        case WM_NCMOUSEMOVE: {
            if (auto *tb = findVisibleTopBar(this)) {
                tb->setMaximizeButtonHovered(msg->wParam == HTMAXBUTTON);
            }

            if (msg->wParam == HTMAXBUTTON) {
                TRACKMOUSEEVENT tme{sizeof(tme)};
                tme.dwFlags = TME_LEAVE | TME_NONCLIENT;
                tme.hwndTrack = msg->hwnd;
                TrackMouseEvent(&tme);
            }
            break;
        }

        case WM_NCMOUSELEAVE: {
            if (auto *tb = findVisibleTopBar(this)) {
                tb->setMaximizeButtonHovered(false);
            }
            break;
        }

        case WM_MOUSEMOVE: {
            if (auto *tb = findVisibleTopBar(this)) {
                tb->setMaximizeButtonHovered(false);
            }
            break;
        }
        case WM_NCLBUTTONDOWN: {
            if (msg->wParam == HTMAXBUTTON) {
                *result = 0;
                return true;
            }
            break;
        }

        case WM_ERASEBKGND: {
            *result = 1;
            return true;
        }

        default:
            break;
    }
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}


void UI::FramelessWindow::changeEvent(QEvent *event) {
    if (event->type() == QEvent::LanguageChange) {
        setWindowTitle(tr("OurPaint"));
        update();
    }

    if (event->type() == QEvent::WindowStateChange) {
#ifdef Q_OS_WIN
        if (auto *tb = findVisibleTopBar(this)) {
            tb->updateMaximizeIcon(isMaximized());
        }
#endif
    }

    QMainWindow::changeEvent(event);
}


QString UI::FramelessWindow::loadStyle(const QString& path) {
    QFile file(path);
    if (!file.exists()) {
        qWarning() << "Resource not found:" << path;
        return "";
    }

    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        qWarning() << "Failed to open style file:" << path;
        return "";
    }

    return QString::fromUtf8(file.readAll());
}


QString UI::FramelessWindow::loadStyles(const QStringList& files) {
    QString style;
    for (const auto& file: files) {
        style += loadStyle(file);
    }
    return style;
}


void UI::FramelessWindow::showEvent(QShowEvent *event) {
#ifdef Q_OS_WIN
    applyNativeWindowStyles();
    if (auto *tb = findVisibleTopBar(this)) {
        tb->updateMaximizeIcon(isMaximized());
    }
#endif
    QMainWindow::showEvent(event);
}


void UI::FramelessWindow::initFonts() {

    int id1 = QFontDatabase::addApplicationFont(":/Styles/font/static/Inter-Regular.ttf");
    int id2 = QFontDatabase::addApplicationFont(":/Styles/font/static/Inter-Medium.ttf");
    int id3 = QFontDatabase::addApplicationFont(":/Styles/font/static/Inter-SemiBold.ttf");

    if (id1 == -1 || id2 == -1 || id3 == -1) {
        qDebug() << "Failed to load one of the fonts!";
    }

    QString family = QFontDatabase::applicationFontFamilies(id1).value(0);

    if (family.isEmpty()) {
        qDebug() << "Font family is empty!";
        return;
    }

    QFont font(family);

    font.setHintingPreference(QFont::PreferFullHinting);
    font.setStyleStrategy(QFont::PreferAntialias);
    font.setStyleStrategy(QFont::PreferQuality);

    qApp->setFont(font);
}


void UI::FramelessWindow::resizeEvent(QResizeEvent *event) { QMainWindow::resizeEvent(event); }


bool UI::FramelessWindow::event(QEvent *event) {
    if (event->type() == QEvent::DragLeave && fileDragPreview_) {
        fileDragPreview_->hide();
    }
    return QMainWindow::event(event);
}


void UI::FramelessWindow::paintEvent(QPaintEvent *e) { QMainWindow::paintEvent(e); }


namespace {
    bool isOurpPath(const QString& path) {
        return QFileInfo(path).suffix().compare("ourp", Qt::CaseInsensitive) == 0;
    }
}

void UI::FramelessWindow::dragEnterEvent(QDragEnterEvent* event) {
    if (!event->mimeData()->hasUrls()) { return; }
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile() || !isOurpPath(url.toLocalFile())) { continue; }
        if (!fileDragPreview_) {
            fileDragPreview_ = new QLabel(this);
            fileDragPreview_->setAttribute(Qt::WA_TransparentForMouseEvents);
            fileDragPreview_->setStyleSheet("QLabel { background: #172b49; color: #eaf3ff; border: 1px solid #3989f5; border-radius: 10px; padding: 9px 14px; font-weight: 600; }");
            auto* shadow = new QGraphicsDropShadowEffect(fileDragPreview_);
            shadow->setBlurRadius(22);
            shadow->setOffset(0, 5);
            shadow->setColor(QColor(20, 105, 220, 100));
            fileDragPreview_->setGraphicsEffect(shadow);
        }
        fileDragPreview_->setText(QStringLiteral("  ◈  %1").arg(QFileInfo(url.toLocalFile()).fileName()));
        fileDragPreview_->adjustSize();
        fileDragPreview_->raise();
        fileDragPreview_->show();
        event->acceptProposedAction();
        return;
    }
}

void UI::FramelessWindow::dragMoveEvent(QDragMoveEvent* event) {
    if (!event->mimeData()->hasUrls()) { return; }
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile() || !isOurpPath(url.toLocalFile())) { continue; }
        if (fileDragPreview_) {
            fileDragPreview_->move(event->position().toPoint() + QPoint(18, 18));
            fileDragPreview_->raise();
        }
        event->acceptProposedAction();
        return;
    }
}

void UI::FramelessWindow::dropEvent(QDropEvent* event) {
    if (fileDragPreview_) { fileDragPreview_->hide(); }
    if (!event->mimeData()->hasUrls()) { return; }

    event->acceptProposedAction();

    QStringList paths;
    paths.reserve(event->mimeData()->urls().size());

    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile())
            { continue; }
        const QString path = url.toLocalFile();
        if (isOurpPath(path))
            { paths.append(path); }
    }

    if (paths.isEmpty())
        { return; }

    for (const QString& path : paths)
        { emit ourpFileDropped(path); }
}
