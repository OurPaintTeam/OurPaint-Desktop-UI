#ifndef OURPAINT_UI_NOTIFICATIONTOAST_H
#define OURPAINT_UI_NOTIFICATIONTOAST_H

#include "NotificationSeverity.h"

#include <QWidget>

class QLabel;

namespace UI {
    class NotificationToast final : public QWidget {
        Q_OBJECT

    public:
        explicit NotificationToast(const QString& message, NotificationSeverity severity,
                                   QWidget *parent = nullptr);
        void setMessage(const QString& message, NotificationSeverity severity);
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QLabel *messageLabel_{nullptr};
        NotificationSeverity severity_{NotificationSeverity::Info};
    };
}

#endif // OURPAINT_UI_NOTIFICATIONTOAST_H
