#ifndef OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H
#define OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H

#include <QObject>
#include <QQueue>
#include <QTimer>

namespace UI {
    class UIManager;

    class NotificationManager final : public QObject {
        Q_OBJECT

    public:
        explicit NotificationManager(UI::UIManager& uiManager);
        void enqueue(const QString& message);
        void setEnabled(bool enabled);

    private:
        void showNext();

        UI::UIManager& uiManager_;
        QQueue<QString> queue_;
        QTimer displayTimer_;
        bool enabled_{true};
        bool showing_{false};
    };
}

#endif // OURPAINT_UI_WIDGETS_NOTIFICATIONMANAGER_H
