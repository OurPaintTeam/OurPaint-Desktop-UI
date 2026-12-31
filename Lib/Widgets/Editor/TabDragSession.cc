#include "TabDragSession.h"

#include <QApplication>
#include <QCursor>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>

#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/TabMetrics.h"
#include "../../Appearance/Metrics/TimingMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Windows/WindowPlatform.h"
#include "DocumentTabWidget.h"
#include "TabPanelWidget.h"

#ifndef OURPAINT_WASM
void UI::TabDragSession::endReorder() {
    reordering_ = nullptr;
    dragStartIndex_.reset();
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

bool UI::TabDragSession::eventFilter(QObject *watched, QEvent *event) {
    auto *source = draggedTab_ ? draggedTab_ : reordering_;
    if (!source || !event) {
        return false;
    }
    const bool escape = event->type() == QEvent::KeyPress && static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape;
    const bool leaving = (event->type() == QEvent::WindowDeactivate && watched == panel_.window()) || (event->type() == QEvent::Hide && watched == &panel_);
    if (escape || leaving) {
        source->cancelDrag();
        restoreSource();
        return escape;
    }
    if (!draggedTab_ || watched == draggedTab_->nameButton()) {
        return false;
    }
    if (event->type() == QEvent::MouseMove) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->buttons() & Qt::LeftButton) {
            updateDetachedTabDrag(mouseEvent->globalPosition().toPoint());
            return true;
        }
    }
    if (event->type() == QEvent::MouseButtonRelease) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (mouseEvent->button() == Qt::LeftButton) {
            handleTabDragFinished(draggedTab_, mouseEvent->globalPosition().toPoint(), true);
            return true;
        }
    }
    return false;
}
#endif

void UI::TabDragSession::removing(DocumentTabWidget *tab) {
#ifdef OURPAINT_WASM
    Q_UNUSED(tab);
#else
    if (reordering_) {
        reordering_->cancelDrag();
        endReorder();
    }
    dragStartIndex_.reset();
    if (draggedTab_ == tab) {
        clearFloatingPreview();
        if (tabPlaceholder_) {
            panel_.tabsLayout_->removeWidget(tabPlaceholder_);
            tabPlaceholder_->deleteLater();
            tabPlaceholder_ = nullptr;
        }
        draggedTab_ = nullptr;
        panel_.tabViewport_->widget()->setMinimumHeight(Metrics::Geometry::ZERO_SIZE);
    }
#endif
}

void UI::TabDragSession::reorderTab(DocumentTabWidget *tab, const int globalX) {
    const int currentIndex = panel_.tabs_.indexOf(tab);
    if (currentIndex < 0 || tab == panel_.pendingNewTab_) {
        return;
    }

    const int destination = targetIndex(tab, globalX);
    if (destination == currentIndex) {
        return;
    }
    const auto first = qMin(currentIndex, destination);
    const auto last = qMax(currentIndex, destination);
    QHash<QWidget *, QRect> positions;
    QVector<QWidget *> shifted;
    shifted.reserve(last - first);
    for (int i = first; i <= last; ++i) {
        auto *other = panel_.tabs_.at(i);
        if (other != tab) {
            positions.insert(other, other->geometry());
            shifted.append(other);
        }
    }
    panel_.stopReorderAnimation();
    panel_.tabs_.move(currentIndex, destination);
    // Keep every existing layout item alive. Only the leading tab can change its edge marker.
    auto *item = panel_.tabsLayout_->takeAt(currentIndex);
    panel_.tabsLayout_->insertItem(destination, item);
    if (first == 0) {
        panel_.tabs_.first()->setHasLeftTab(false);
        panel_.tabs_.at(currentIndex == 0 ? destination : 1)->setHasLeftTab(true);
    }
    panel_.tabsLayout_->activate();
    panel_.animateTabStripShift(positions, shifted, tab);
}

int UI::TabDragSession::targetIndex(const DocumentTabWidget *tab, int globalX) const {
    // All tab geometries are local to the same viewport child, including when scrolled.
    const int x = panel_.tabViewport_->widget()->mapFromGlobal(QPoint(globalX, 0)).x();
    int result = 0;
    for (const auto *other : panel_.tabs_) {
        if (other == tab) {
            continue;
        }
        if (x <= other->geometry().center().x()) {
            break;
        }
        ++result;
    }
    return result;
}

void UI::TabDragSession::handleTabDragMoved(DocumentTabWidget *tab, const QPoint &globalPosition, const bool detached) {
#ifdef OURPAINT_WASM
    Q_UNUSED(detached);
    panel_.setActiveTab(tab);
    reorderTab(tab, globalPosition.x());
#else
    if (!dragStartIndex_ && !draggedTab_) {
        dragStartIndex_ = panel_.tabs_.indexOf(tab);
        reordering_ = tab;
        qApp->installEventFilter(this);
    }
    if (detached) {
        if (draggedTab_ != tab) {
            startDetachedTabDrag(tab, globalPosition);
        }
        updateDetachedTabDrag(globalPosition);
        return;
    }

    if (draggedTab_ == tab) {
        updateDetachedTabDrag(globalPosition);
        return;
    }
    reorderTab(tab, globalPosition.x());
#endif
}

void UI::TabDragSession::handleTabDragFinished(DocumentTabWidget *tab, const QPoint &globalPosition, const bool detached) {
#ifdef OURPAINT_WASM
    Q_UNUSED(tab);
    Q_UNUSED(globalPosition);
    Q_UNUSED(detached);
#else
    if (!detached) {
        endReorder();
        panel_.setActiveTab(tab);
        return;
    }
    if (draggedTab_ != tab) {
        if (!draggedTab_) {
            endReorder();
        }
        return;
    }

    updateDetachedTabDrag(globalPosition);
    if (isDockPosition(globalPosition)) {
        dockDraggedTab();
        panel_.setActiveTab(tab);
        return;
    }
    detachDraggedTab();
#endif
}

#ifndef OURPAINT_WASM
void UI::TabDragSession::startDetachedTabDrag(DocumentTabWidget *tab, const QPoint &globalPosition) {
    if (!tab || tab == panel_.pendingNewTab_ || draggedTab_) {
        return;
    }

    const int layoutIndex = panel_.tabsLayout_->indexOf(tab);
    if (layoutIndex < 0) {
        return;
    }

    panel_.stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = panel_.captureTabStripGeometries();
    draggedTab_ = tab;
    reordering_ = nullptr;
    tab->hide();
    panel_.rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(panel_.tabs_.size());
    for (auto *currentTab : panel_.tabs_) {
        if (currentTab != tab) {
            animatedWidgets.append(currentTab);
        }
    }
    animatedWidgets.append(panel_.addTabButton_);
    panel_.animateTabStripShift(startingGeometries, animatedWidgets, tab);

    floatingPreview_ = new DocumentTabWidget(tab->document(), &panel_);
    setWidgetName(*floatingPreview_, WidgetName::FloatingDocumentTabPreview);
    floatingPreview_->setHasLeftTab(panel_.tabs_.indexOf(tab) > 0);
    floatingPreview_->setActive(tab->isActive());
    floatingPreview_->setDetachedPreviewAppearance(true);
    floatingPreview_->setAttribute(Qt::WA_ShowWithoutActivating);
    if (!usesWayland()) {
        const Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus;
        const bool x11 = QGuiApplication::platformName() == QStringLiteral("xcb");
        floatingPreview_->setWindowFlags(x11 ? flags | Qt::ToolTip | Qt::WindowTransparentForInput : flags | Qt::Tool);
    }
    floatingPreview_->setAttribute(Qt::WA_TranslucentBackground);
    floatingPreview_->setAttribute(Qt::WA_NoSystemBackground);
    floatingPreview_->setAutoFillBackground(false);
    QPalette previewPalette = floatingPreview_->palette();
    previewPalette.setColor(QPalette::Window, Qt::transparent);
    floatingPreview_->setPalette(previewPalette);
    if (usesWayland()) {
        // A cursor surface follows the pointer even over the embedded native canvas.
        floatingPreview_->resize(tab->size());
        QApplication::setOverrideCursor(QCursor(floatingPreview_->grab()));
        connect(floatingPreview_, &QObject::destroyed, qApp, []() { QApplication::restoreOverrideCursor(); });
    } else {
        floatingPreview_->move(globalPosition - floatingPreview_->rect().center());
        floatingPreview_->show();
        floatingPreview_->raise();
    }
}

void UI::TabDragSession::updateDetachedTabDrag(const QPoint &globalPosition) {
    if (!draggedTab_ || !floatingPreview_) {
        return;
    }

    if (!usesWayland()) {
        moveFloatingPreview(globalPosition);
    }
    if (!isDockPosition(globalPosition)) {
        removeDetachedPlaceholder();
        return;
    }

    moveDetachedPlaceholder(targetIndex(draggedTab_, globalPosition.x()));
}

void UI::TabDragSession::moveDetachedPlaceholder(const int targetIndex) {
    const int currentIndex = panel_.tabs_.indexOf(draggedTab_);
    if (currentIndex < 0 || targetIndex < 0 || targetIndex >= panel_.tabs_.size()) {
        return;
    }

    if (currentIndex == targetIndex && tabPlaceholder_) {
        return;
    }

    panel_.stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = panel_.captureTabStripGeometries();
    if (!tabPlaceholder_) {
        tabPlaceholder_ = new QWidget(panel_.tabViewport_->widget());
        setWidgetName(*tabPlaceholder_, WidgetName::DocumentTabDragPlaceholder);
        tabPlaceholder_->setFixedSize(draggedTab_->size());
        tabPlaceholder_->setAttribute(Qt::WA_TransparentForMouseEvents);
    }
    if (currentIndex != targetIndex) {
        panel_.tabs_.move(currentIndex, targetIndex);
    }
    tabPlaceholder_->show();
    panel_.rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(panel_.tabs_.size());
    for (auto *tab : panel_.tabs_) {
        if (tab != draggedTab_) {
            animatedWidgets.append(tab);
        }
    }
    animatedWidgets.append(panel_.addTabButton_);
    panel_.animateTabStripShift(startingGeometries, animatedWidgets, draggedTab_);
}

void UI::TabDragSession::removeDetachedPlaceholder() {
    if (!tabPlaceholder_) {
        return;
    }

    panel_.stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = panel_.captureTabStripGeometries();
    panel_.tabsLayout_->removeWidget(tabPlaceholder_);
    tabPlaceholder_->deleteLater();
    tabPlaceholder_ = nullptr;
    panel_.rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(panel_.tabs_.size());
    for (auto *tab : panel_.tabs_) {
        if (tab != draggedTab_) {
            animatedWidgets.append(tab);
        }
    }
    animatedWidgets.append(panel_.addTabButton_);
    panel_.animateTabStripShift(startingGeometries, animatedWidgets, draggedTab_);
}

void UI::TabDragSession::clearFloatingPreview() {
    stopFloatingPositionAnimation();
    if (QApplication::instance()) {
        QApplication::instance()->removeEventFilter(this);
    }
    delete floatingPreview_;
    floatingPreview_ = nullptr;
}

void UI::TabDragSession::dockDraggedTab() {
    if (!draggedTab_) {
        return;
    }

    dragStartIndex_.reset();
    clearFloatingPreview();

    if (tabPlaceholder_) {
        panel_.tabsLayout_->removeWidget(tabPlaceholder_);
        tabPlaceholder_->deleteLater();
        tabPlaceholder_ = nullptr;
    }
    draggedTab_->show();
    draggedTab_->nameButton()->setDown(false);
    draggedTab_ = nullptr;
    panel_.rebuildTabStripLayout();
    panel_.tabViewport_->widget()->setMinimumHeight(Metrics::Geometry::ZERO_SIZE);
    panel_.revealActiveTab();
}

void UI::TabDragSession::detachDraggedTab() {
    if (!draggedTab_) {
        return;
    }

    const DocumentID documentId = draggedTab_->document().id;
    restoreSource();
    panel_.requestDocumentDetach(documentId);
}

void UI::TabDragSession::restoreSource() {
    panel_.stopReorderAnimation();
    // Restore the source before dispatch. The host may confirm synchronously.
    const qsizetype currentIndex = panel_.tabs_.indexOf(draggedTab_ ? draggedTab_ : reordering_);
    if (currentIndex >= 0 && dragStartIndex_ && *dragStartIndex_ >= 0 && *dragStartIndex_ < panel_.tabs_.size()) {
        panel_.tabs_.move(currentIndex, *dragStartIndex_);
    }
    if (draggedTab_) {
        dockDraggedTab();
    } else {
        endReorder();
        panel_.rebuildTabStripLayout();
        panel_.revealActiveTab();
    }
}
#endif
#ifndef OURPAINT_WASM
void UI::TabDragSession::moveFloatingPreview(const QPoint &globalPosition) {
    if (!floatingPreview_) {
        return;
    }

    const QPoint targetPosition = globalPosition - QPoint(floatingPreview_->width() / 2, floatingPreview_->height() / 2);
    if (floatingPreview_->pos() == targetPosition) {
        return;
    }

    stopFloatingPositionAnimation();
    auto *animation = new QPropertyAnimation(floatingPreview_, "pos", this);
    floatingPositionAnimation_ = animation;
    animation->setDuration(Metrics::Timing::DOCUMENT_TAB_FLOAT_ANIMATION_MS);
    animation->setStartValue(floatingPreview_->pos());
    animation->setEndValue(targetPosition);
    animation->setEasingCurve(QEasingCurve::OutCubic);
    connect(animation, &QPropertyAnimation::finished, this, [this, animation]() {
        if (floatingPositionAnimation_ == animation) {
            floatingPositionAnimation_ = nullptr;
        }
        animation->deleteLater();
    });
    animation->start();
}

bool UI::TabDragSession::isDockPosition(const QPoint &globalPosition) const {
    return panel_.isVisible() && panel_.rect().contains(panel_.mapFromGlobal(globalPosition));
}
#endif

#ifndef OURPAINT_WASM
void UI::TabDragSession::stopFloatingPositionAnimation() {
    if (!floatingPositionAnimation_) {
        return;
    }
    floatingPositionAnimation_->stop();
    floatingPositionAnimation_->deleteLater();
    floatingPositionAnimation_ = nullptr;
}
#endif
