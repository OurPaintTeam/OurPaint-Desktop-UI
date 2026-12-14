#ifndef OURPAINT_UI_NOTIFICATIONTOAST_H
#define OURPAINT_UI_NOTIFICATIONTOAST_H

#include <QWidget>

class QLabel;

namespace UI {
    class NotificationToast final : public QWidget {
        Q_OBJECT

    public:
        explicit NotificationToast(const QString& message, QWidget *parent = nullptr);
        void setMessage(const QString& message);

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        QLabel *messageLabel_{nullptr};
    };
}

#endif // OURPAINT_UI_NOTIFICATIONTOAST_H
