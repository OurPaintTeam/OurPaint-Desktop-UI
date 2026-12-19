#include "NotificationToast.h"

#include "../Appearance/AppTheme.h"
#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Windows/WindowPlatform.h"

#include <QLabel>
#include <QPainter>
#include <QPaintEvent>
#include <QVBoxLayout>

namespace UI {
    namespace {
        Qt::WindowFlags notificationWindowFlags() {
            const Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus;
            if (usesWayland() || QGuiApplication::platformName() == QStringLiteral("xcb")) {
                return flags | Qt::ToolTip | Qt::WindowTransparentForInput;
            }
            return flags | Qt::Tool;
        }
    }
}

UI::NotificationToast::NotificationToast(const QString& message, const NotificationSeverity severity,
                                         QWidget *parent)
    : QWidget(parent, notificationWindowFlags()),
      messageLabel_(new QLabel(this)) {
    setWidgetName(*this, WidgetName::NotificationToast);
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_TransparentForMouseEvents);
    setAttribute(Qt::WA_ShowWithoutActivating);
    setFocusPolicy(Qt::NoFocus);

    messageLabel_->setTextFormat(Qt::PlainText);
    messageLabel_->setWordWrap(true);
    messageLabel_->setFont(AppTheme::font(TypographyRole::Body));
    messageLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto *layout = new QVBoxLayout(this);
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    layout->setContentsMargins(Metrics::NOTIFICATION_HORIZONTAL_INSET,
                               Metrics::NOTIFICATION_VERTICAL_INSET,
                               Metrics::NOTIFICATION_HORIZONTAL_INSET,
                               Metrics::NOTIFICATION_VERTICAL_INSET);
    layout->addWidget(messageLabel_);
    setMessage(message, severity);
}

void UI::NotificationToast::setMessage(const QString& message, const NotificationSeverity severity) {
    if (!messageLabel_) {
        return;
    }
    severity_ = severity;
    messageLabel_->setText(message);
    messageLabel_->setForegroundRole(severity_ == NotificationSeverity::Error
                                         ? QPalette::HighlightedText
                                         : QPalette::WindowText);
    updateGeometry();
    update();
}

QSize UI::NotificationToast::sizeHint() const {
    const qint32 height = qBound(Metrics::NOTIFICATION_MINIMUM_HEIGHT,
                                 heightForWidth(Metrics::NOTIFICATION_WIDTH),
                                 Metrics::NOTIFICATION_MAXIMUM_HEIGHT);
    return {Metrics::NOTIFICATION_WIDTH, height};
}

void UI::NotificationToast::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const auto& palette = AppTheme::currentPalette();
    const QColor background = severity_ == NotificationSeverity::Error
                                  ? palette.danger
                                  : palette.panelBackground;
    painter.setPen(severity_ == NotificationSeverity::Error ? palette.danger : palette.panelBorder);
    painter.setBrush(background);
    painter.drawRoundedRect(rect().adjusted(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                            -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL),
                            Metrics::NOTIFICATION_RADIUS, Metrics::NOTIFICATION_RADIUS);
}
