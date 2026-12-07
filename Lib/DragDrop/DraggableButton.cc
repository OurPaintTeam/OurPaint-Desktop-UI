#include "DraggableButton.h"

#include <QMouseEvent>

namespace {
    constexpr int K_BUTTON_SIZE_PX = 25;
} // namespace


UI::DraggableButton::DraggableButton(const QString& text,
                                     QWidget *parent)
    : QPushButton(text, parent) {
    setFixedSize(K_BUTTON_SIZE_PX, K_BUTTON_SIZE_PX);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setObjectName(QStringLiteral("DoubleClickButton"));
}


UI::DraggableButton::DraggableButton(const QIcon& icon,
                                     QWidget *parent)
    : QPushButton(parent) {
    setIcon(icon);
    setFixedSize(K_BUTTON_SIZE_PX, K_BUTTON_SIZE_PX);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setObjectName(QStringLiteral("DoubleClickButton"));
}


void UI::DraggableButton::mousePressEvent(QMouseEvent *e) {
    if (e->button() == Qt::RightButton) {
        emit rightClicked();
    }

    QPushButton::mousePressEvent(e);
}
