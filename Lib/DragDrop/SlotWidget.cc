#include "SlotWidget.h"

#include <QApplication>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDragLeaveEvent>
#include <QHBoxLayout>
#include <QMimeData>
#include <QVBoxLayout>
#include <QApplication>
#include <QHash>
#include <QEasingCurve>
#include <QColor>
#include <QStyle>

#include "ContainerWidget.h"
#include "RotatedLabel.h"
#include "ToolTypes.h"

namespace {
    constexpr int K_SLOT_MARGINS_PX = 0;
    constexpr int K_SLOT_SPACING_PX = 25;
    constexpr int K_SEPARATOR_MARGIN_DIP = 8;
    constexpr int K_SEPARATOR_THICKNESS_DIP = 1;
    constexpr int K_SEPARATOR_LENGTH_DIP = 32;
} // namespace

UI::SlotWidget::SlotWidget(const QSet<ContainerType>& acceptedTypes,
                           const Qt::Orientation orientation,
                           QWidget *parent)
    : QWidget(parent)
      , acceptedTypes_(acceptedTypes)
      , orientation_(orientation), layout_(
          (orientation == Qt::Horizontal)
              ? static_cast<QBoxLayout*>(new QHBoxLayout(this))
              : static_cast<QBoxLayout*>(new QVBoxLayout(this))
      ) {
    setAcceptDrops(true);

    layout_->setContentsMargins(K_SLOT_MARGINS_PX, K_SLOT_MARGINS_PX, K_SLOT_MARGINS_PX, K_SLOT_MARGINS_PX);
    layout_->setSpacing(K_SLOT_SPACING_PX);

    createPlaceholder();
    setAttribute(Qt::WA_StyledBackground, true);
    setObjectName(QStringLiteral("SlotWidget"));
    dropIndicator_ = new QWidget(this);
    dropIndicator_->setObjectName(QStringLiteral("DropIndicator"));
    dropIndicator_->setAttribute(Qt::WA_StyledBackground, true);
    dropIndicator_->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    dropIndicator_->hide();
    translate();
}


void UI::SlotWidget::insert(ContainerWidget *c) {
    if (!c) {
        return;
    }

    const bool wasEmpty = containers_.isEmpty();

    removePlaceholder();

    c->setCurrentSlot(this);
    c->setParent(this);
    c->setOrientation(orientation_);

    const int insertAt = qBound(
        0,
        dropInsertIndex_ < 0 ? containers_.size() : dropInsertIndex_,
        containers_.size()
    );

    int layoutIndex = layout_->count();

    if (insertAt < containers_.size()) {
        layoutIndex = layout_->indexOf(containers_[insertAt]);
    } else {
        if (stretchAdded_ && stretchWidget_) {
            layoutIndex = layout_->indexOf(stretchWidget_);
        }

        if (layoutIndex < 0) {
            layoutIndex = layout_->count();
        }
    }

    const auto align = (orientation_ == Qt::Horizontal)
                           ? (Qt::AlignLeft | Qt::AlignVCenter)
                           : (Qt::AlignHCenter | Qt::AlignTop);

    if (wasEmpty) {
        addStretch();
    }

    layout_->insertWidget(layoutIndex, c, 0, align);
    containers_.insert(insertAt, c);

    updateStretchPosition();
    updateSeparators();
    clearDropPreview();
}


void UI::SlotWidget::setSeparatorsVisible(bool visible) {
    if (separatorsVisible_ == visible) {
        return;
    }

    separatorsVisible_ = visible;
    layout_->setSpacing(visible ? 0 : K_SLOT_SPACING_PX);
    updateSeparators();
}


void UI::SlotWidget::updateSeparators() {
    for (auto *separator: separators_) {
        layout_->removeWidget(separator);
        delete separator;
    }
    separators_.clear();

    if (!separatorsVisible_) {
        return;
    }

    for (qsizetype i = 1; i < containers_.size(); ++i) {
        const bool horizontal = orientation_ == Qt::Horizontal;
        constexpr int extent = 2 * K_SEPARATOR_MARGIN_DIP + K_SEPARATOR_THICKNESS_DIP;
        auto *separator = new QWidget(this);
        separator->setFixedSize(horizontal ? extent : K_SEPARATOR_LENGTH_DIP,
                                horizontal ? K_SEPARATOR_LENGTH_DIP : extent);
        separator->setAttribute(Qt::WA_TransparentForMouseEvents, true);

        auto *line = new QWidget(separator);
        line->setObjectName(QStringLiteral("ToolContainerSeparator"));
        line->setAttribute(Qt::WA_StyledBackground, true);
        if (horizontal) {
            line->setGeometry(K_SEPARATOR_MARGIN_DIP, 0, K_SEPARATOR_THICKNESS_DIP, K_SEPARATOR_LENGTH_DIP);
        } else {
            line->setGeometry(0, K_SEPARATOR_MARGIN_DIP, K_SEPARATOR_LENGTH_DIP, K_SEPARATOR_THICKNESS_DIP);
        }

        layout_->insertWidget(layout_->indexOf(containers_[i]), separator, 0, Qt::AlignCenter);
        separators_.append(separator);
        separator->show();
    }
}


void UI::SlotWidget::dragEnterEvent(QDragEnterEvent *e) {
    if (!e->mimeData()->hasFormat("application/x-container") ||
        !e->mimeData()->hasFormat("application/x-window-id")) { return; }
    if (e->mimeData()->data("application/x-window-id").toULongLong() != reinterpret_cast<quintptr>(window())) {
        return;
    }
    auto *c = containerFromEvent(e);
    updateDropPreview(e->position().toPoint(), canAccept(c));
    e->acceptProposedAction();
}


void UI::SlotWidget::dragMoveEvent(QDragMoveEvent *e) {
    if (!e->mimeData()->hasFormat("application/x-container")) { return; }
    auto *c = containerFromEvent(e);
    updateDropPreview(e->position().toPoint(), canAccept(c));
    e->acceptProposedAction();
}


void UI::SlotWidget::dragLeaveEvent(QDragLeaveEvent *e) {
    clearDropPreview();
    QWidget::dragLeaveEvent(e);
}


void UI::SlotWidget::updateDropPreview(const QPoint& position, bool allowed) {
    dropAllowed_ = allowed;
    const bool horizontal = orientation_ == Qt::Horizontal;
    const int axis = horizontal ? position.x() : position.y();
    int bestIndex = containers_.size();
    int marker = horizontal ? width() - 3 : height() - 3;
    auto *previousTarget = highlightedContainer_;
    highlightedContainer_ = nullptr;
    for (int i = 0; i < containers_.size(); ++i) {
        auto *item = containers_[i];
        const QRect r = item->geometry();
        const int center = horizontal ? r.center().x() : r.center().y();
        if (axis < center) {
            bestIndex = i;
            marker = horizontal ? r.left() - 2 : r.top() - 2;
            highlightedContainer_ = item;
            break;
        }
        highlightedContainer_ = item;
    }
    if (bestIndex == containers_.size() && !containers_.isEmpty()) {
        const QRect last = containers_.last()->geometry();
        marker = horizontal ? last.right() + 1 : last.bottom() + 1;
    }
    if (previousTarget && previousTarget != highlightedContainer_) {
        previousTarget->setProperty("dockDropTarget", false);
        previousTarget->style()->unpolish(previousTarget);
        previousTarget->style()->polish(previousTarget);
    }
    dropInsertIndex_ = bestIndex;
    //  dropIndicator_
    if (dropIndicator_->property("dropAllowed").toBool() != allowed
        || !dropIndicator_->property("dropAllowed").isValid()) {
        dropIndicator_->setProperty("dropAllowed", allowed);
        dropIndicator_->style()->unpolish(dropIndicator_);
        dropIndicator_->style()->polish(dropIndicator_);
    }

    if (horizontal) {
        dropIndicator_->setGeometry(
            qBound(0, marker - 3, qMax(0, width() - 6)), 2, 6, qMax(8, height() - 4));
    } else {
        dropIndicator_->setGeometry(
            2, qBound(0, marker - 3, qMax(0, height() - 6)), qMax(8, width() - 4), 6);
    }
    dropIndicator_->show();
    dropIndicator_->raise();

    //  highlightedContainer_
    if (highlightedContainer_) {
        highlightedContainer_->setProperty("dockDropTarget", true);

        if (highlightedContainer_->property("dockDropAllowed").toBool() != allowed
            || !highlightedContainer_->property("dockDropAllowed").isValid()) {
            highlightedContainer_->setProperty("dockDropAllowed", allowed);
            highlightedContainer_->style()->unpolish(highlightedContainer_);
            highlightedContainer_->style()->polish(highlightedContainer_);
        }
    }
}


void UI::SlotWidget::clearDropPreview() {
    if (highlightedContainer_) {
        highlightedContainer_->setProperty("dockDropTarget", false);
        highlightedContainer_->style()->unpolish(highlightedContainer_);
        highlightedContainer_->style()->polish(highlightedContainer_);
    }
    highlightedContainer_ = nullptr;
    dropInsertIndex_ = -1;
    if (dropIndicator_) { dropIndicator_->hide(); }
}


void UI::SlotWidget::dropEvent(QDropEvent *e) {
    auto *c = containerFromEvent(e);

    if (!canAccept(c)) {
        clearDropPreview();
        return;
    }

    // Let the layout position containers after a drop.
    const int requestedIndex = dropInsertIndex_;
    auto *oldSlot = qobject_cast<SlotWidget*>(c->parentWidget());
    if (oldSlot) {
        const int oldIndex = oldSlot->containers_.indexOf(c);
        oldSlot->removeContainer(c);
        if (oldSlot == this && requestedIndex > oldIndex) {
            dropInsertIndex_ = requestedIndex - 1;
        }
        oldSlot->layout_->invalidate();
        oldSlot->layout_->activate();
    }

    insert(c);
    layout_->invalidate();
    layout_->activate();

    if (c->type() == ContainerType::Side) {
        emit migrateContainer(c);
    }

    clearDropPreview();
    e->acceptProposedAction();
}


bool UI::SlotWidget::canAccept(const ContainerWidget *c) const {
    return c && acceptedTypes_.contains(c->type());
}


UI::ContainerWidget* UI::SlotWidget::containerFromEvent(const QDropEvent *e) {
    constexpr auto K_CONTAINER_MIME_TYPE = "application/x-container";
    if (!e->mimeData()->hasFormat(K_CONTAINER_MIME_TYPE)) {
        return nullptr;
    }

    const quintptr ptr = static_cast<quintptr>(
        e->mimeData()->data(K_CONTAINER_MIME_TYPE).toULongLong());

    // Resolve only against live widgets. A forged/stale pointer is rejected.
    for (QWidget *widget: QApplication::allWidgets()) {
        if (reinterpret_cast<quintptr>(widget) == ptr) { return qobject_cast<ContainerWidget*>(widget); }
    }
    return nullptr;
}


void UI::SlotWidget::removeContainer(ContainerWidget *c) {
    layout_->removeWidget(c);
    containers_.removeOne(c);

    c->setParent(nullptr);
    c->setCurrentSlot(nullptr);
    updateSeparators();

    if (containers_.isEmpty()) {
        removeStretch();
        createPlaceholder();
    }
}


void UI::SlotWidget::createPlaceholder() {
    if (placeholder_) {
        return;
    }

    placeholder_ = new UI::RotatedLabel("", this);
    placeholder_->setAlignment(Qt::AlignCenter);
    placeholder_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    if (orientation_ == Qt::Vertical) {
        constexpr int verticalAngle = 90;
        placeholder_->setAngle(verticalAngle);
    }

    layout_->addWidget(placeholder_);
}


void UI::SlotWidget::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::SlotWidget::translate() const {
    if (placeholder_) {
        placeholder_->setToolTip(UI::SlotWidget::tr("Drop here"));
    }
}


void UI::SlotWidget::removePlaceholder() {
    if (!placeholder_) {
        return;
    }

    layout_->removeWidget(placeholder_);
    delete placeholder_;
    placeholder_ = nullptr;
}


void UI::SlotWidget::addStretch() {
    if (stretchAdded_) {
        return;
    }

    stretchWidget_ = new QWidget(this);

    if (orientation_ == Qt::Horizontal) {
        stretchWidget_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        stretchWidget_->setMinimumWidth(0);
    } else {
        stretchWidget_->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Expanding);
        stretchWidget_->setMinimumHeight(0);
    }

    stretchWidget_->setAttribute(Qt::WA_TransparentForMouseEvents, false);
    stretchWidget_->setAcceptDrops(true);
    stretchWidget_->installEventFilter(this);


    layout_->addWidget(stretchWidget_);
    stretchAdded_ = true;
}


void UI::SlotWidget::removeStretch() {
    if (!stretchAdded_ || !stretchWidget_) {
        return;
    }

    layout_->removeWidget(stretchWidget_);
    delete stretchWidget_;
    stretchWidget_ = nullptr;
    stretchAdded_ = false;
}


void UI::SlotWidget::updateStretchPosition() {
    if (!stretchAdded_ || !stretchWidget_) {
        return;
    }

    layout_->removeWidget(stretchWidget_);
    layout_->addWidget(stretchWidget_);
}


bool UI::SlotWidget::eventFilter(QObject *obj, QEvent *event) {
    if (obj == stretchWidget_) {
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto *dragEvent = static_cast<QDragMoveEvent*>(event);
            auto *c = containerFromEvent(dragEvent);
            updateDropPreview(stretchWidget_->mapTo(this, dragEvent->position().toPoint()), canAccept(c));
            dragEvent->acceptProposedAction();
            return true;
        } else {
            if (event->type() == QEvent::Drop) {
                auto *dropEvent = static_cast<QDropEvent*>(event);
                auto *c = containerFromEvent(dropEvent);
                if (c && canAccept(c)) {
                    dropInsertIndex_ = containers_.size();
                    if (auto *oldSlot = qobject_cast<SlotWidget*>(c->parentWidget())) {
                        oldSlot->removeContainer(c);
                    }
                    insert(c);
                    clearDropPreview();
                    dropEvent->acceptProposedAction();
                    return true;
                }
                clearDropPreview();
                return true;
            }
        }
    }

    return QWidget::eventFilter(obj, event);
}
