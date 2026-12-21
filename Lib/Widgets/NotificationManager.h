#ifndef OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H
#define OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H

#include <QObject>
#include <QQueue>
#include <QTimer>

#include "NotificationSeverity.h"

namespace UI {
class UIManager;

class NotificationManager final : public QObject {
    Q_OBJECT

public:
    explicit NotificationManager(UI::UIManager& uiManager);
    void enqueue(const QString& message, NotificationSeverity severity = NotificationSeverity::Info);
    void setEnabled(bool enabled);

private:
    struct Notification final {
        QString message;
        NotificationSeverity severity{NotificationSeverity::Info};
    };

    void showNext();

    UI::UIManager& uiManager_;
    QQueue<Notification> queue_;
    QQueue<Notification> errorQueue_;
    QTimer displayTimer_;
    bool enabled_{true};
    bool showing_{false};
    NotificationSeverity displayedSeverity_{NotificationSeverity::Info};
};
}  // namespace UI

#endif  // OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H
