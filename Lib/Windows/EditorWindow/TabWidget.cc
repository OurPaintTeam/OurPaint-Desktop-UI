#include "TabWidget.h"

#include <QApplication>
#include <QCursor>
#include <QDrag>
#include <QHBoxLayout>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QStyle>
#include <QToolButton>
#include <QLineEdit>
#include <QPainter>
#include <QPropertyAnimation>
#include <QSequentialAnimationGroup>
#include <QEasingCurve>
#include <QAbstractAnimation>
#include <QGraphicsDropShadowEffect>
#include <QPixmap>
#include <utility>

#include "RenameTabLineEdit.h"


namespace UI {
}

namespace {
    constexpr int MAX_TAB_TEXT_WIDTH = 120;
    constexpr int K_TAB_HORIZONTAL_PADDING_PX = 8;
    constexpr int K_TAB_LAYOUT_SPACING_PX = 4;
    constexpr int K_CLOSE_BUTTON_WIDTH_PX = 16;
    constexpr auto K_TAB_MIME_TYPE = "application/x-tab-id";
} // namespace


bool UI::TabWidget::eventFilter(QObject *obj, QEvent *event) {
    if (obj == nameButton_) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            startRename();
            return true;
        }

        if (event->type() == QEvent::MouseButtonPress) {
            if (const auto *mouseEvent = dynamic_cast<QMouseEvent*>(event); mouseEvent->button() == Qt::LeftButton) {
                dragStartPos_ = mouseEvent->pos();
            }
        }

        if (event->type() == QEvent::MouseMove) {
            if (const auto *mouseEvent = dynamic_cast<QMouseEvent*>(event); (mouseEvent->buttons() & Qt::LeftButton)
                                                                      && (mouseEvent->pos() - dragStartPos_).manhattanLength() >= QApplication::startDragDistance()) {
                startDrag();
                return true;
            }
        }
    }

    return QWidget::eventFilter(obj, event);
}


UI::TabWidget::TabWidget(QWidget *parent, ProjectData data)
    : QWidget(parent), nameButton_(new QPushButton(this))
      , closeButton_(new QToolButton(this)), layout_(new QHBoxLayout(this)), fileData_(std::move(data)),
      edit_(new RenameTabLineEdit(this)) {
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);
    setMaximumWidth(140);

    layout_->setContentsMargins(K_TAB_HORIZONTAL_PADDING_PX, 0, K_TAB_HORIZONTAL_PADDING_PX, 0);
    layout_->setSpacing(K_TAB_LAYOUT_SPACING_PX);
    nameButton_->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Expanding);

    closeButton_->setText("✕");
    closeButton_->setFixedWidth(K_CLOSE_BUTTON_WIDTH_PX);
    closeButton_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    layout_->addWidget(nameButton_);
    layout_->addWidget(closeButton_);

    applyInactiveStyle();

    connect(nameButton_, &QPushButton::clicked, this, [this]() {
        emit clickedTriggered(this);
    });

    connect(closeButton_, &QToolButton::clicked, this, [this]() {
        emit closeRequestedTriggered(this);
    });

    edit_->hide();
    edit_->setText(fileData_.name);
    edit_->setFrame(false);
    edit_->setObjectName("TabLineEdit");
    connect(edit_, &RenameTabLineEdit::escapePressed, this, &TabWidget::cancelRename);

    layout_->insertWidget(0, edit_);

    connect(edit_, &QLineEdit::returnPressed, this, &TabWidget::finishRename);

    connect(edit_, &RenameTabLineEdit::focusLost, this, &TabWidget::cancelRename);

    nameButton_->installEventFilter(this);
    nameButton_->setText(fileData_.name);
    setObjectName(QStringLiteral("TabWidgetActive"));
    translate();
}


void UI::TabWidget::setActive(const bool active) {
    active ? applyActiveStyle() : applyInactiveStyle();
}


void UI::TabWidget::startRename() {
    edit_->setText(fileData_.name);
    nameButton_->hide();
    edit_->show();

    edit_->setFocus();
    edit_->selectAll();
}


void UI::TabWidget::setName(const QString& name) {
    fileData_.name = name;

    const QString displayText = elideText(name, MAX_TAB_TEXT_WIDTH);
    nameButton_->setText(displayText);
    nameButton_->setToolTip(name);
}


qint64 UI::TabWidget::getFileId() const {
    return fileData_.id;
}


void UI::TabWidget::setOwnerWindow(QWidget *win) {
    ownerWindow_ = win;
}


void UI::TabWidget::mousePressEvent(QMouseEvent *e) {
    if (e->button() == Qt::LeftButton) {
        dragStartPos_ = e->pos();
    }

    if (e->button() == Qt::RightButton) {
        emit rightClickedTriggered(this, e->pos());
        return;
    }

    QWidget::mousePressEvent(e);
}


void UI::TabWidget::mouseMoveEvent(QMouseEvent *e) {
    if (!(e->buttons() & Qt::LeftButton)) { return; }
    if ((e->pos() - dragStartPos_).manhattanLength() < QApplication::startDragDistance()) { return; }
    startDrag();
}


void UI::TabWidget::finishRename() {
    const QString newName = edit_->text().trimmed();

    if (!newName.isEmpty()) {
        emit renameTriggered(fileData_.id, newName);
    }

    edit_->hide();
    nameButton_->show();
}


void UI::TabWidget::startDrag() {
    auto drag = std::make_unique<QDrag>(this);
    auto mime = std::make_unique<QMimeData>();

    mime->setData(K_TAB_MIME_TYPE, QByteArray::number(fileData_.id));
    mime->setData("application/x-window-id", QByteArray::number(reinterpret_cast<quintptr>(ownerWindow_)));

    drag->setMimeData(mime.release());

    // Keep a crisp, branded preview attached to the pointer while moving a tab.
    QPixmap preview(size() * devicePixelRatioF());
    preview.setDevicePixelRatio(devicePixelRatioF());
    preview.fill(Qt::transparent);
    render(&preview);
    // Keep the dragged tab visible under the pointer.
    QPixmap floating(preview.size() + QSize(18, 18));
    floating.setDevicePixelRatio(devicePixelRatioF());
    floating.fill(Qt::transparent);
    {
        QPainter painter(&floating);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setOpacity(0.38);
        QRectF cardRect(9.0, 9.0, width(), height());
        painter.setPen(QPen(QColor(75, 145, 235, 110), 1.0));
        painter.setBrush(QColor(28, 38, 54, 238));
        painter.drawRoundedRect(cardRect, 7.0, 7.0);
        painter.drawPixmap(QPoint(9, 9), preview);
    }
    drag->setPixmap(floating);
    drag->setHotSpot(QPoint(qMin(24, width() / 3) + 9, height() / 2 + 9));
    drag->setDragCursor(floating, Qt::MoveAction);
    drag->setDragCursor(floating, Qt::CopyAction);

    emit dragStarted(this);
    const Qt::DropAction action = drag->exec(Qt::MoveAction);
    emit dragFinished(this, action);
    // Detach only after an unaccepted drop outside the source window.
    const QPoint globalPos = QCursor::pos();
    if (action == Qt::IgnoreAction && ownerWindow_
        && !ownerWindow_->frameGeometry().contains(globalPos)) {
        emit draggedOutTriggered(this);
        return;
    }

    if (action == Qt::IgnoreAction) {
        // Rejected drops spring back to their original slot with a tiny lift.
        const QRect restingGeometry = geometry();
        auto *spring = new QSequentialAnimationGroup(this);
        auto *lift = new QPropertyAnimation(this, "geometry", spring);
        lift->setDuration(90);
        lift->setStartValue(restingGeometry);
        lift->setEndValue(restingGeometry.translated(0, -4));
        lift->setEasingCurve(QEasingCurve::OutCubic);
        auto *settle = new QPropertyAnimation(this, "geometry", spring);
        settle->setDuration(170);
        settle->setStartValue(restingGeometry.translated(0, -4));
        settle->setEndValue(restingGeometry);
        settle->setEasingCurve(QEasingCurve::OutBack);
        spring->addAnimation(lift);
        spring->addAnimation(settle);
        spring->start(QAbstractAnimation::DeleteWhenStopped);
    }
}


void UI::TabWidget::cancelRename() {
    if (edit_) {
        edit_->hide();
    }
    nameButton_->show();
    emit cancelRenameTriggered();
}


QString UI::TabWidget::elideText(const QString& text, int maxWidth) const {
    QFontMetrics fm(nameButton_->font());
    return fm.elidedText(text, Qt::ElideRight, maxWidth);
}


void UI::TabWidget::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::TabWidget::translate() const {
    if (closeButton_) {
        closeButton_->setToolTip(UI::TabWidget::tr("Close file"));
    }
}


void UI::TabWidget::applyInactiveStyle() {
    nameButton_->setObjectName("NameButtonTabInActive");
    closeButton_->setObjectName("CloseButtonTabInActive");
    setObjectName(QStringLiteral("TabWidgetInActive"));
    cancelRename();

    style()->unpolish(this);
    style()->polish(this);
    update();
}


void UI::TabWidget::applyActiveStyle() {
    nameButton_->setObjectName("NameButtonTabActive");
    closeButton_->setObjectName("CloseButtonTabActive");
    setObjectName(QStringLiteral("TabWidgetActive"));

    style()->unpolish(this);
    style()->polish(this);
    update();
}
