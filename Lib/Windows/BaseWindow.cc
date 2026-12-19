#include "BaseWindow.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Localization/TranslationManager.h"
#include "../Pages/BasePage.h"
#include "Chrome/IWindowChrome.h"
#include "WindowPlatform.h"

#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QEasingCurve>
#include <QGraphicsOpacityEffect>
#include <QLayout>
#include <QMimeData>
#include <QPropertyAnimation>
#include <QPointer>
#include <QSet>
#include <QSizePolicy>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QTimer>
#include <QUrl>
#include <QWindow>

#include <utility>

namespace {
    constexpr qint32 WINDOW_FADE_DURATION_MS = 180;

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

    void acceptProjectFileDrag(QDropEvent *event) {
        if ((event->possibleActions() & Qt::CopyAction) && !projectFiles(event->mimeData()).isEmpty()) {
            event->setDropAction(Qt::CopyAction);
            event->accept();
        } else {
            event->ignore();
        }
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

void UI::BaseWindow::present(const bool animateAppearance, std::function<void()> finished) {
    const bool shouldAnimateAppearance = animateAppearance && !hasBeenPresented_ && !usesWayland();
    hasBeenPresented_ = true;
    if (shouldAnimateAppearance) {
        setWindowOpacity(0.0);
    }

    if (isMinimized()) {
        setWindowState(windowState() & ~Qt::WindowMinimized);
    }
    show();
    if (usesWayland()) {
        pageStack_->setFocus(Qt::ActiveWindowFocusReason);
        if (finished) {
            finished();
        }
        return;
    }
    raise();
    activateWindow();
    if (shouldAnimateAppearance) {
        animateWindowOpacity(1.0, std::move(finished));
    } else if (finished) {
        finished();
    }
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

void UI::BaseWindow::animateWindowOpacity(const qreal targetOpacity,
                                         std::function<void()> finished) {
    if (usesWayland()) {
        if (finished) {
            // A close request must return before its completion callback calls close() again.
            QTimer::singleShot(0, this, std::move(finished));
        }
        return;
    }
    if (windowOpacityAnimation_) {
        QPropertyAnimation *previousAnimation = windowOpacityAnimation_.data();
        windowOpacityAnimation_.clear();
        previousAnimation->stop();
        previousAnimation->deleteLater();
    }

    auto *animation = new QPropertyAnimation(this, "windowOpacity", this);
    windowOpacityAnimation_ = animation;
    animation->setDuration(WINDOW_FADE_DURATION_MS);
    animation->setStartValue(windowOpacity());
    animation->setEndValue(targetOpacity);
    animation->setEasingCurve(targetOpacity > windowOpacity()
                                  ? QEasingCurve::OutCubic
                                  : QEasingCurve::InCubic);
    connect(animation, &QPropertyAnimation::finished, this,
            [this, animation, finished = std::move(finished)]() mutable {
                if (windowOpacityAnimation_.data() == animation) {
                    windowOpacityAnimation_.clear();
                }
                animation->deleteLater();
                if (finished) {
                    finished();
                }
            });
    animation->start();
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

void UI::BaseWindow::fadeInPage(BasePage *page, std::function<void()> finished) {
    if (!page || pageStack_->indexOf(page) < 0) {
        return;
    }
    finishPageTransition();
    // Start the native renderer immediately. Only the surrounding widgets fade in.
    auto *effect = new QGraphicsOpacityEffect(page);
    assignObjectName(*effect, QStringLiteral("ui.window.pageOpacity"));
    effect->setOpacity(0.0);
    page->setGraphicsEffect(effect);
    pageStack_->setCurrentWidget(page);
    finishPageTransition();

    auto *animation = new QPropertyAnimation(effect, "opacity", effect);
    assignObjectName(*animation, QStringLiteral("ui.window.firstEditorFade"));
    animation->setDuration(WINDOW_FADE_DURATION_MS);
    animation->setStartValue(0.0);
    animation->setEndValue(1.0);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, page,
            [page, finished = std::move(finished)]() {
                page->setGraphicsEffect(nullptr);
                if (finished) {
                    finished();
                }
            }, Qt::QueuedConnection);
    animation->start();
}

void UI::BaseWindow::setCurrentPage(BasePage *page, const bool fadeInAfterTransition,
                                    std::function<void()> finished) {
    if (!page || pageStack_->indexOf(page) < 0) {
        return;
    }

    if (pendingPage_) {
        finishPageTransition();
    }

    if (usesWayland()) {
        pageStack_->setCurrentWidget(page);
        finishPageTransition();
        if (finished) {
            finished();
        }
        return;
    }

    const QSize currentWindowSize = size();
#ifdef Q_OS_LINUX
    const bool preserveWindowSize = false;
#else
    const bool preserveWindowSize = isVisible() && !isMaximized() && !isFullScreen();
#endif
    QWidget *currentPage = pageStack_->currentWidget();
    if (currentPage == page) {
        finishPageTransition();
        if (!fadeInAfterTransition) {
            setWindowOpacity(0.0);
        }
        if (finished) {
            finished();
        }
    } else if (!currentPage || !isVisible() || pageStack_->width() <= 0) {
        pageStack_->setCurrentWidget(page);
        finishPageTransition();
        if (!fadeInAfterTransition) {
            setWindowOpacity(0.0);
        }
        if (finished) {
            finished();
        }
    } else {
        pendingPage_ = page;
        animateWindowOpacity(0.0, [this, page, preserveWindowSize, currentWindowSize,
                                   fadeInAfterTransition, finished = std::move(finished)]() mutable {
            if (pendingPage_ != page) {
                return;
            }

            pageStack_->setCurrentWidget(page);
            pendingPage_.clear();
            for (int index = 0; index < pageStack_->count(); ++index) {
                QWidget *stackedPage = pageStack_->widget(index);
                stackedPage->setGeometry(pageStack_->rect());
                if (stackedPage == page) {
                    stackedPage->show();
                    stackedPage->raise();
                } else {
                    stackedPage->hide();
                }
            }
            if (preserveWindowSize && isVisible() && !isMaximized() && !isFullScreen()) {
                resize(currentWindowSize);
            }
            if (fadeInAfterTransition) {
                animateWindowOpacity(1.0, std::move(finished));
            } else {
                setWindowOpacity(0.0);
                if (finished) {
                    finished();
                }
            }
        });
    }

    if (preserveWindowSize && !pendingPage_) {
        QTimer::singleShot(0, this, [this, currentWindowSize]() {
            if (isVisible() && !isMaximized() && !isFullScreen()) {
                resize(currentWindowSize);
            }
        });
    }
}

void UI::BaseWindow::finishPageTransition() {
    if (pendingPage_) {
        if (windowOpacityAnimation_) {
            QPropertyAnimation *animation = windowOpacityAnimation_.data();
            windowOpacityAnimation_.clear();
            animation->stop();
            animation->deleteLater();
        }
        if (pageStack_->indexOf(pendingPage_) >= 0) {
            pageStack_->setCurrentWidget(pendingPage_);
        }
        pendingPage_.clear();
        setWindowOpacity(1.0);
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

bool UI::BaseWindow::acceptsProjectFileDrops() const {
    return true;
}

void UI::BaseWindow::dragEnterEvent(QDragEnterEvent *event) {
    if (!acceptsProjectFileDrops()) {
        event->ignore();
        return;
    }
    acceptProjectFileDrag(event);
}

void UI::BaseWindow::dragMoveEvent(QDragMoveEvent *event) {
    if (!acceptsProjectFileDrops()) {
        event->ignore();
        return;
    }
    acceptProjectFileDrag(event);
}

void UI::BaseWindow::dropEvent(QDropEvent *event) {
    if (!acceptsProjectFileDrops()) {
        event->ignore();
        return;
    }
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
