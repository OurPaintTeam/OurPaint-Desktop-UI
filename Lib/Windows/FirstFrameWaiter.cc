#include "FirstFrameWaiter.h"

#include <QOpenGLWindow>
#include <QTimer>

#include "../Controls/ObjectName.h"
#include "../Controls/WidgetName.h"

namespace {
constexpr qint32 FIRST_FRAME_TIMEOUT_MS = 3000;
}  // namespace

UI::FirstFrameWaiter::FirstFrameWaiter(QObject* parent) : QObject(parent) { assignObjectName(*this, ObjectName::FIRST_FRAME_WAITER); }

void UI::FirstFrameWaiter::start(QWindow* render) {
    cancel();
    auto* window = qobject_cast<QOpenGLWindow*>(render);
    if (!window || window->isValid()) {
        return;
    }

    // Each wait has its own receiver so queued events cannot complete a later wait.
    auto* timer = new QTimer(this);
    timeout_ = timer;
    assignObjectName(*timer, ObjectName::FIRST_FRAME_TIMEOUT);
    timer->setSingleShot(true);
    const auto finish = [this, timer]() {
        if (timeout_ != timer) {
            return;
        }
        cancel();
        emit ready();
    };
    connect(timer, &QTimer::timeout, timer, finish);
    connect(window, &QOpenGLWindow::frameSwapped, timer, finish);
    connect(window, &QObject::destroyed, timer, [this, timer]() {
        if (timeout_ == timer) {
            cancel();
            emit renderDestroyed();
        }
    });
    timer->start(FIRST_FRAME_TIMEOUT_MS);
}

void UI::FirstFrameWaiter::cancel() {
    if (timeout_) {
        timeout_->stop();
        timeout_->deleteLater();
        timeout_ = nullptr;
    }
}

bool UI::FirstFrameWaiter::isWaiting() const { return timeout_ != nullptr; }
