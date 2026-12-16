#include "BaseWindow.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Localization/TranslationManager.h"
#include "../Pages/BasePage.h"
#include "Chrome/IWindowChrome.h"

#include <QDragEnterEvent>
#include <QEasingCurve>
#include <QLayout>
#include <QMimeData>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>
#include <QPointer>
#include <QSet>
#include <QSizePolicy>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QWindow>

namespace {
    constexpr qint32 PAGE_TRANSITION_DURATION_MS = 220;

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
    if (QStackedLayout *stackLayout = qobject_cast<QStackedLayout *>(pageStack_->layout())) {
        stackLayout->setStackingMode(QStackedLayout::StackAll);
        stackLayout->setSizeConstraint(QLayout::SetNoConstraint);
    }
    setCentralWidget(pageStack_);
    setAcceptDrops(true);
    setMinimumSize(Metrics::APPLICATION_WINDOW_MINIMUM_WIDTH,
                   Metrics::APPLICATION_WINDOW_MINIMUM_HEIGHT);

    connect(pageStack_, &QStackedWidget::currentChanged, this, [this]() {
        refreshChrome();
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
    if (!page) {
        return;
    }
    pageStack_->addWidget(page);
    if (pageStack_->currentWidget() != page) {
        page->hide();
    }
}

void UI::BaseWindow::setCurrentPage(BasePage *page) {
    if (!page || pageStack_->indexOf(page) < 0) {
        return;
    }

    if (pageTransition_) {
        finishPageTransition();
    }

    const QSize currentWindowSize = size();
    const bool preserveWindowSize = isVisible() && !isMaximized() && !isFullScreen();
    QWidget *currentPage = pageStack_->currentWidget();
    if (currentPage == page) {
        finishPageTransition();
    } else if (!currentPage || !isVisible() || pageStack_->width() <= 0) {
        pageStack_->setCurrentWidget(page);
        finishPageTransition();
    } else {
        const QRect pageGeometry = pageStack_->rect();
        const qint32 direction = pageStack_->indexOf(page) > pageStack_->indexOf(currentPage) ? 1 : -1;
        const qint32 horizontalOffset = direction * pageGeometry.width();

        pageStack_->setCurrentWidget(page);
        for (int index = 0; index < pageStack_->count(); ++index) {
            QWidget *stackedPage = pageStack_->widget(index);
            if (stackedPage != currentPage && stackedPage != page) {
                stackedPage->hide();
            }
        }

        currentPage->setGeometry(pageGeometry);
        currentPage->show();
        page->setGeometry(pageGeometry.translated(horizontalOffset, 0));
        page->show();
        page->raise();

        auto *transition = new QParallelAnimationGroup(this);
        pageTransition_ = transition;
        auto *outgoingAnimation = new QPropertyAnimation(currentPage, "geometry", transition);
        outgoingAnimation->setDuration(PAGE_TRANSITION_DURATION_MS);
        outgoingAnimation->setStartValue(pageGeometry);
        outgoingAnimation->setEndValue(pageGeometry.translated(-horizontalOffset, 0));
        outgoingAnimation->setEasingCurve(QEasingCurve::InOutCubic);
        transition->addAnimation(outgoingAnimation);

        auto *incomingAnimation = new QPropertyAnimation(page, "geometry", transition);
        incomingAnimation->setDuration(PAGE_TRANSITION_DURATION_MS);
        incomingAnimation->setStartValue(pageGeometry.translated(horizontalOffset, 0));
        incomingAnimation->setEndValue(pageGeometry);
        incomingAnimation->setEasingCurve(QEasingCurve::InOutCubic);
        transition->addAnimation(incomingAnimation);

        connect(transition, &QParallelAnimationGroup::finished,
                this, &BaseWindow::finishPageTransition);
        transition->start();
    }

    if (preserveWindowSize) {
        QTimer::singleShot(0, this, [this, currentWindowSize]() {
            if (isVisible() && !isMaximized() && !isFullScreen()) {
                resize(currentWindowSize);
            }
        });
    }
}

void UI::BaseWindow::finishPageTransition() {
    if (pageTransition_) {
        QParallelAnimationGroup *transition = pageTransition_.data();
        pageTransition_.clear();
        transition->stop();
        transition->deleteLater();
    }

    QWidget *currentPage = pageStack_->currentWidget();
    for (int index = 0; index < pageStack_->count(); ++index) {
        QWidget *page = pageStack_->widget(index);
        page->setGeometry(pageStack_->rect());
        if (page == currentPage) {
            page->show();
            page->raise();
        } else {
            page->hide();
        }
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
