#include "BaseWindow.h"
#include "NotificationManager.h"

#include <QShowEvent>
#include <QAbstractAnimation>
#include <QPropertyAnimation>
#include <QParallelAnimationGroup>
#include <QEasingCurve>
#include <QRect>
#include <QMoveEvent>
#include <QApplication>
#include <QWidget>
#include <QGuiApplication>
#include <QScreen>


UI::BaseWindow::BaseWindow(QWidget *parent)
    : FramelessWindow(parent) {
    if (!notificationManager_) {
        notificationManager_ = new NotificationManager(this, this);
    }
}


void UI::BaseWindow::addNotification(const QString& text) const {
    if (notificationManager_) {
        notificationManager_->addNotification(text);
    }
}


void UI::BaseWindow::includeNotificationManager(const bool enabled) {
    if (notificationManager_) {
        notificationManager_->setEnabled(enabled);
    }
}


void UI::BaseWindow::showEvent(QShowEvent *event) {
    FramelessWindow::showEvent(event);

    // A restrained fade-and-rise entrance gives detached editor windows
    // a clear origin without changing their final geometry or size.
    if (entranceAnimationPlayed_ || isMinimized()) {
        return;
    }
    entranceAnimationPlayed_ = true;

    const QRect finalGeometry = geometry();
    const qreal finalOpacity = windowOpacity();
    setWindowOpacity(0.0);
    setGeometry(finalGeometry.translated(0, 10));

    auto *entrance = new QParallelAnimationGroup(this);

    auto *fade = new QPropertyAnimation(this, "windowOpacity", entrance);
    fade->setDuration(190);
    fade->setStartValue(0.0);
    fade->setEndValue(finalOpacity);
    fade->setEasingCurve(QEasingCurve::OutCubic);

    auto *rise = new QPropertyAnimation(this, "geometry", entrance);
    rise->setDuration(240);
    rise->setStartValue(geometry());
    rise->setEndValue(finalGeometry);
    rise->setEasingCurve(QEasingCurve::OutCubic);

    entrance->addAnimation(fade);
    entrance->addAnimation(rise);
    entrance->start(QAbstractAnimation::DeleteWhenStopped);
}


void UI::BaseWindow::moveEvent(QMoveEvent *event) {
    FramelessWindow::moveEvent(event);

    // Magnetic docking is enabled only for detached editor windows.
    if (!property("enableMagneticSnap").toBool() || !isVisible()
        || property("magneticSnapInProgress").toBool()) {
        return;
    }

    constexpr int snapDistance = 16;
    QRect candidate = geometry();
    int bestDistance = snapDistance + 1;
    QPoint snappedTopLeft = candidate.topLeft();

    const auto consider = [&](int distance, const QPoint& position) {
        if (distance >= 0 && distance < bestDistance) {
            bestDistance = distance;
            snappedTopLeft = position;
        }
    };

    for (QWidget *other: QApplication::topLevelWidgets()) {
        if (!other || other == this || !other->isVisible()
            || other->isMinimized() || other->isHidden()) {
            continue;
        }
        const QRect target = other->frameGeometry();
        if (candidate.bottom() >= target.top() - snapDistance
            && candidate.top() <= target.bottom() + snapDistance) {
            consider(qAbs(candidate.right() - target.left()),
                     QPoint(target.left() - candidate.width(), candidate.y()));
            consider(qAbs(candidate.left() - target.right()),
                     QPoint(target.right() + 1, candidate.y()));
        }
        if (candidate.right() >= target.left() - snapDistance
            && candidate.left() <= target.right() + snapDistance) {
            consider(qAbs(candidate.bottom() - target.top()),
                     QPoint(candidate.x(), target.top() - candidate.height()));
            consider(qAbs(candidate.top() - target.bottom()),
                     QPoint(candidate.x(), target.bottom() + 1));
        }
    }

    if (bestDistance <= snapDistance && snappedTopLeft != candidate.topLeft()) {
        setProperty("magneticSnapInProgress", true);
        move(snappedTopLeft);
        setProperty("magneticSnapInProgress", false);
    }
}
