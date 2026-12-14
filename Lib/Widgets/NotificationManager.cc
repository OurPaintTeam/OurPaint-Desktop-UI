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
        if (queue_.isEmpty()) {
            uiManager_.hideNotification();
            return;
        }
        showNext();
    });
}

void UI::NotificationManager::enqueue(const QString& message) {
    if (!enabled_ || message.trimmed().isEmpty() || message.contains(QChar::Null)) {
        return;
    }
    queue_.enqueue(message);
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
        displayTimer_.stop();
        queue_.clear();
        showing_ = false;
        uiManager_.hideNotification();
        return;
    }
    showNext();
}

void UI::NotificationManager::showNext() {
    if (!enabled_ || showing_ || queue_.isEmpty()) {
        return;
    }
    const QString message = queue_.dequeue();
    uiManager_.showNotification(message);
    showing_ = true;
    displayTimer_.start(Metrics::NOTIFICATION_DISPLAY_DURATION_MS);
}
