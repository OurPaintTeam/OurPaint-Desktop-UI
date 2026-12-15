#include "BaseWindow.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Localization/TranslationManager.h"
#include "../Pages/BasePage.h"
#include "Chrome/IWindowChrome.h"

#include <QDragEnterEvent>
#include <QLayout>
#include <QMimeData>
#include <QPointer>
#include <QSet>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QWindow>

namespace {
    QStringList projectFiles(const QMimeData *data) {
        QStringList paths;
        if (!data || !data->hasUrls()) {
            return paths;
        }
        QSet<QString> seen;
        const auto urls = data->urls();
        for (const auto& url : urls) {
            if (!url.isValid() || !url.isLocalFile() || !url.host().isEmpty() ||
                url.hasQuery() || url.hasFragment()) {
                continue;
            }

            const QString path = url.toLocalFile();
            if (path.isEmpty() || path.contains(QChar::Null) || seen.contains(path)) {
                continue;
            }
            seen.insert(path);
            paths.append(path);
        }
        return paths;
    }
}

UI::BaseWindow::BaseWindow(const WidgetName name, const TextId title, QWidget *parent)
    : FramelessWindow(parent), pageStack_(new QStackedWidget(this)) {
    setWidgetName(*this, name);
    TranslationManager::instance().registerWindowTitle(*this, title);
    setFocusPolicy(Qt::StrongFocus);

    setWidgetName(*pageStack_, WidgetName::PageStack);
    pageStack_->setFocusPolicy(Qt::StrongFocus);
    pageStack_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    if (QLayout *stackLayout = pageStack_->layout()) {
        stackLayout->setSizeConstraint(QLayout::SetNoConstraint);
    }
    setCentralWidget(pageStack_);
    setAcceptDrops(true);
    setMinimumSize(Metrics::APPLICATION_WINDOW_MINIMUM_WIDTH,
                   Metrics::APPLICATION_WINDOW_MINIMUM_HEIGHT);

    connect(pageStack_, &QStackedWidget::currentChanged, this, [this]() {
        if (auto *chrome = windowChrome()) {
            chrome->setMaximizedState(isMaximized());
        }
    });
}

void UI::BaseWindow::present() {
    if (isMinimized()) {
        setWindowState(windowState() & ~Qt::WindowMinimized);
    }
    show();
    raise();
    activateWindow();
    const QPointer<BaseWindow> guard(this);
    QTimer::singleShot(0, this, [guard]() {
        if (!guard || !guard->isVisible()) {
            return;
        }
        guard->raise();
        guard->activateWindow();
        if (QWindow *handle = guard->windowHandle()) {
            handle->requestActivate();
        }
        guard->pageStack_->setFocus(Qt::ActiveWindowFocusReason);
    });
}

void UI::BaseWindow::addPage(BasePage *page) {
    pageStack_->addWidget(page);
}

void UI::BaseWindow::setCurrentPage(BasePage *page) {
    const QSize currentWindowSize = size();
    const bool preserveWindowSize = isVisible() && !isMaximized() && !isFullScreen();
    pageStack_->setCurrentWidget(page);
    if (preserveWindowSize) {
        QTimer::singleShot(0, this, [this, currentWindowSize]() {
            if (isVisible() && !isMaximized() && !isFullScreen()) {
                resize(currentWindowSize);
            }
        });
    }
}

bool UI::BaseWindow::isPageCurrent(const BasePage *page) const {
    return page && pageStack_->currentWidget() == page;
}

UI::IWindowChrome *UI::BaseWindow::windowChrome() const {
    const auto *page = qobject_cast<BasePage *>(pageStack_->currentWidget());
    return page ? page->windowChrome() : nullptr;
}

void UI::BaseWindow::dragEnterEvent(QDragEnterEvent *event) {
    if ((event->possibleActions() & Qt::CopyAction) && !projectFiles(event->mimeData()).isEmpty()) {
        event->setDropAction(Qt::CopyAction);
        event->accept();
    } else {
        event->ignore();
    }
}

void UI::BaseWindow::dropEvent(QDropEvent *event) {
    const auto paths = projectFiles(event->mimeData());
    if (!(event->possibleActions() & Qt::CopyAction) || paths.isEmpty()) {
        event->ignore();
        return;
    }
    event->setDropAction(Qt::CopyAction);
    event->accept();
    const QPointer<BaseWindow> guard(this);
    for (const auto& path : paths) {
        emit projectFileDropped(path);
        if (!guard) {
            return;
        }
    }
}
