#ifndef OURPAINT_DESKTOP_UI_BASEWINDOW_H
#define OURPAINT_DESKTOP_UI_BASEWINDOW_H

#include "FramelessWindow.h"

class QShowEvent;
class QMoveEvent;

namespace UI {
    class NotificationManager;


    class BaseWindow : public FramelessWindow {
        Q_OBJECT

    public:
        explicit BaseWindow(QWidget *parent = nullptr);
        ~BaseWindow() override = default;

        void addNotification(const QString& text) const;

    protected:
        void showEvent(QShowEvent *event) override;
        void moveEvent(QMoveEvent *event) override;
        void includeNotificationManager(bool enabled);

        NotificationManager *notificationManager_{nullptr};
        bool entranceAnimationPlayed_{false};
    };
}
#endif
