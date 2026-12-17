#include "NotificationManager.h"

#include "../Appearance/Metrics.h"
#include <Application/UIManager.h>
#include <Controls/WidgetName.h>

UI::NotificationManager::NotificationManager(UI::UIManager& uiManager)
    : QObject(nullptr), uiManager_(uiManager) {
    assignObjectName(*this, QStringLiteral("ui.notifications"));
    assignObjectName(displayTimer_, QStringLiteral("ui.notifications.timeout"));
    displayTimer_.setSingleShot(true);
    QObject::connect(&displayTimer_, &QTimer::timeout, this, [this]() {
        showing_ = false;
        showNext();
    });
    QObject::connect(&uiManager_, &UIManager::notificationPresentationReady,
                     this, &NotificationManager::showNext);
}

void UI::NotificationManager::enqueue(const QString& message, const NotificationSeverity severity) {
    if (message.trimmed().isEmpty() || message.contains(QChar::Null)) {
        return;
    }
    const Notification notification{message, severity};
    if (severity == NotificationSeverity::Error) {
        errorQueue_.enqueue(notification);
        if (showing_ && displayedSeverity_ == NotificationSeverity::Info) {
            displayTimer_.stop();
            showing_ = false;
        }
        showNext();
        return;
    }
    if (!enabled_) {
        return;
    }
    queue_.enqueue(notification);
    if (!showing_) {
        showNext();
    }
}

void UI::NotificationManager::setEnabled(const bool enabled) {
    if (enabled_ == enabled) {
        return;
    }
    enabled_ = enabled;
    if (!enabled_) {
        queue_.clear();
        if (showing_ && displayedSeverity_ == NotificationSeverity::Info) {
            displayTimer_.stop();
            showing_ = false;
        }
        if (!showing_) {
            showNext();
        }
        return;
    }
    showNext();
}

void UI::NotificationManager::showNext() {
    if (showing_) {
        return;
    }
    if (errorQueue_.isEmpty() && (!enabled_ || queue_.isEmpty())) {
        uiManager_.hideNotification();
        return;
    }
    if (!uiManager_.isNotificationPresentationReady()) {
        return;
    }
    const Notification notification = errorQueue_.isEmpty() ? queue_.dequeue() : errorQueue_.dequeue();
    displayedSeverity_ = notification.severity;
    uiManager_.showNotification(notification.message, notification.severity);
    showing_ = true;
    displayTimer_.start(Metrics::NOTIFICATION_DISPLAY_DURATION_MS);
}
