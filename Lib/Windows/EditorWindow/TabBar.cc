#include "TabBar.h"

#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QMimeData>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QScroller>
#include <QSizePolicy>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QPainter>
#include <QPaintEvent>
#include <QDragLeaveEvent>
#include <QParallelAnimationGroup>
#include <QHash>
#include <QFrame>
#include <QEasingCurve>


#include "TabMenu.h"
#include "TabWidget.h"


namespace UI {
    class TabDropOverlay final : public QWidget {
    public:
        explicit TabDropOverlay(QWidget *parent) : QWidget(parent) {
            setAttribute(Qt::WA_TransparentForMouseEvents, true);
            setAttribute(Qt::WA_NoSystemBackground, true);
            setAttribute(Qt::WA_TranslucentBackground, true);
            hide();
        }


        void setPreview(int x, const QRect& target) {
            x_ = x;
            target_ = target;
            show();
            raise();
            update();
        }


        void clear() {
            hide();
            x_ = -1;
            target_ = {};
        }

    protected:
        void paintEvent(QPaintEvent *) override {
            if (x_ < 0) { return; }
            QPainter painter(this);
            painter.setRenderHint(QPainter::Antialiasing);
            const QColor blue(55, 139, 239);
            if (target_.isValid()) {
                painter.setPen(QPen(blue, 1.5));
                painter.setBrush(QColor(55, 139, 239, 42));
                painter.drawRoundedRect(QRectF(target_).adjusted(1, 2, -1, -2), 5, 5);
            }
            painter.setPen(Qt::NoPen);
            painter.setBrush(blue);
            painter.drawRoundedRect(QRectF(x_ - 1.5, 2, 3, height() - 4), 1.5, 1.5);
            painter.setBrush(QColor(55, 139, 239, 42));
            painter.drawRoundedRect(QRectF(x_ - 5, 2, 10, height() - 4), 5, 5);
        }

    private:
        int x_{-1};
        QRect target_;
    };
}

namespace UI {
}


UI::TabBar::TabBar(QWidget *parent)
    : QWidget(parent), tabBar_(new QWidget(this)),
      tabLayout_(new QHBoxLayout(tabBar_)), mainLayout_(new QHBoxLayout(this)),
      scrollArea_(new QScrollArea(this)),
      ownerWindow_(window()) {
    setObjectName(QStringLiteral("TabBar"));

    setAcceptDrops(true);
    constexpr auto sizeH = 32;
    setFixedHeight(sizeH);
    setAttribute(Qt::WA_StyledBackground, true);

    tabMenu_ = new TabMenu(this);
    connect(tabMenu_, &UI::TabMenu::tabMenuTriggered,
            this, &TabBar::onTabMenuAction);

    tabBar_->setObjectName(QStringLiteral("TabBarWidget"));
    tabBar_->setAttribute(Qt::WA_StyledBackground, true);
    tabBar_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    tabBar_->setMinimumHeight(sizeH);
    dropOverlay_ = new TabDropOverlay(tabBar_);
    dropOverlay_->setGeometry(tabBar_->rect());
    tabBar_->installEventFilter(this);

    mainLayout_->setObjectName(QStringLiteral("TabBarMainLayout"));
    mainLayout_->setContentsMargins(0, 0, 0, 0);
    mainLayout_->setSpacing(0);

    tabLayout_->setObjectName(QStringLiteral("TabBarLayout"));
    tabLayout_->setContentsMargins(0, 0, 0, 0);
    tabLayout_->setSpacing(3);

    // ScrollArea
    scrollArea_->setObjectName(QStringLiteral("ScrollAreaTabBar"));
    scrollArea_->setWidget(tabBar_);
    scrollArea_->setWidgetResizable(true);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setFrameShape(QFrame::NoFrame);

    // viewport
    scrollArea_->viewport()->setObjectName(QStringLiteral("ViewportScrollAreaTabBar"));
    scrollArea_->viewport()->setAttribute(Qt::WA_StyledBackground, true);
    scrollArea_->viewport()->setAcceptDrops(true);
    scrollArea_->viewport()->installEventFilter(this);
    tabBar_->setAcceptDrops(true);

    scrollArea_->horizontalScrollBar()->setObjectName(QStringLiteral("TabBarHScroll"));
    scrollArea_->verticalScrollBar()->setObjectName(QStringLiteral("TabBarVScroll"));
    scrollArea_->horizontalScrollBar()->setAttribute(Qt::WA_StyledBackground, true);
    scrollArea_->verticalScrollBar()->setAttribute(Qt::WA_StyledBackground, true);

    QScroller::grabGesture(scrollArea_->viewport(), QScroller::TouchGesture);

    mainLayout_->addWidget(scrollArea_);

    createPlusButton();
    tabLayout_->addWidget(plusButton_);
    tabLayout_->addStretch();

    translate();
}


void UI::TabBar::onTabMenuAction(UI::tabMenuType type) {
    switch (type) {
        case UI::tabMenuType::deleteTab: {
            if (contextTab_) {
                removeTab(contextTab_);
                emit removeTabTriggered(contextTab_->getFileId());
            }
            break;
        }

        case UI::tabMenuType::renameTab: {
            if (contextTab_) {
                contextTab_->startRename();
            }
            break;
        }

        case UI::tabMenuType::closeTab: {
            if (contextTab_) {
                closeTabSlot(contextTab_->getFileId());
                emit closeTabTriggered(contextTab_->getFileId());
            }
            break;
        }

        case UI::tabMenuType::closeAllTabs: {
            QList<qint64> ids;
            for (auto *tab: tabs_) { ids.append(tab->getFileId()); }
            for (qint64 id: ids) {
                closeTabSlot(id);
                emit closeTabTriggered(id);
            }
            break;
        }

        case UI::tabMenuType::closeAllRightTabs: {
            if (!contextTab_) { return; }
            const int index = tabs_.indexOf(contextTab_);
            if (index == -1) { return; }

            QList<qint64> ids;
            for (int i = index + 1; i < tabs_.size(); ++i) { ids.append(tabs_[i]->getFileId()); }
            for (qint64 id: ids) {
                closeTabSlot(id);
                emit closeTabTriggered(id);
            }
            break;
        }

        case UI::tabMenuType::closeAllLeftTabs: {
            if (!contextTab_) { return; }
            const int index = tabs_.indexOf(contextTab_);
            if (index == -1) { return; }

            QList<qint64> ids;
            for (int i = 0; i < index; ++i) { ids.append(tabs_[i]->getFileId()); }
            for (qint64 id: ids) {
                 closeTabSlot(id);
                emit closeTabTriggered(id);
            }
            break;
        }

        case UI::tabMenuType::closeOtherTabs: {
            if (!contextTab_) { return; }

            QList<qint64> ids;
            for (auto *tab: tabs_) {
                if (tab != contextTab_) { ids.append(tab->getFileId()); }
            }
            for (qint64 id: ids) {
                closeTabSlot(id);
                emit closeTabTriggered(id);
            }
            break;
        }
    }
}


void UI::TabBar::addTabSlot(const ProjectData& data) {
    ownerWindow_ = window();
    auto *tab = new UI::TabWidget(tabBar_, data);
    tab->setOwnerWindow(ownerWindow_);
    tabs_.append(tab);

    const auto plusIndex = tabLayout_->indexOf(plusButton_);
    tabLayout_->insertWidget(plusIndex, tab);

    connect(tab, &UI::TabWidget::renameTriggered, this, &UI::TabBar::renameTabTriggered);
    connect(tab, &UI::TabWidget::clickedTriggered, this, &TabBar::setActiveTabSlot);

    connect(tab, &UI::TabWidget::closeRequestedTriggered, this,
            [this](TabWidget *tab) {
                closeTabSlot(tab->getFileId());
                emit closeTabTriggered(tab->getFileId());
            });

    connect(tab, &UI::TabWidget::draggedOutTriggered, this,
            [this](TabWidget *draggedTab) {
                closeTabSlot(draggedTab->getFileId());
                emit openLightEditorWindowTriggered(draggedTab->getFileId());
            });

    connect(tab, &UI::TabWidget::rightClickedTriggered, this, &UI::TabBar::openTabMenuSlot);
    connect(tab, &UI::TabWidget::dragStarted, this, &UI::TabBar::beginTabDrag);
    connect(tab, &UI::TabWidget::dragFinished, this, &UI::TabBar::finishTabDrag);

    setActiveTabSlot(tab);

    // Fade and rise newly opened tabs into the strip rather than popping in.
    auto *opacity = new QGraphicsOpacityEffect(tab);
    opacity->setOpacity(0.0);
    tab->setGraphicsEffect(opacity);
    // Animate opacity; QHBoxLayout owns tab geometry.
    auto *fade = new QPropertyAnimation(opacity, "opacity", tab);
    fade->setDuration(180);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}


bool UI::TabBar::isEmptyTab() const {
    return tabs_.isEmpty();
}


void UI::TabBar::renameTab(ProjectData& data) {
    for (auto *tab: tabs_) {
        if (tab->getFileId() == data.id) {
            tab->setName(data.name);
            return;
        }
    }
}


qint64 UI::TabBar::getActiveTabId() const {
    return activeTab_ ? activeTab_->getFileId() : -1;
}


void UI::TabBar::setActiveTabId(qint64 id) {
    if (activeTab_ && activeTab_->getFileId() == id) {
        return;
    }
    for (auto *tab: tabs_) {
        if (tab->getFileId() == id) {
            setActiveTabSlot(tab);
            return;
        }
    }
}


void UI::TabBar::deleteTabSlot(const qint64 id) {
    for (auto *tab: tabs_) {
        if (tab->getFileId() == id) {
            removeTab(tab);
            return;
        }
    }
}


bool UI::TabBar::removeTab(TabWidget *tab) {
    if (!tab) {
        return false;
    }

    const int index = tabLayout_->indexOf(tab);
    const bool wasActive = (activeTab_ == tab);

    tabLayout_->removeWidget(tab);

    tabs_.removeOne(tab);

    if (wasActive) {
        activeTab_ = nullptr;
    }

    // Let the closing tab fade away before releasing its widget.
    auto *opacity = new QGraphicsOpacityEffect(tab);
    opacity->setOpacity(1.0);
    tab->setGraphicsEffect(opacity);
    auto *fadeOut = new QPropertyAnimation(opacity, "opacity", tab);
    fadeOut->setDuration(130);
    fadeOut->setStartValue(1.0);
    fadeOut->setEndValue(0.0);
    fadeOut->setEasingCurve(QEasingCurve::InCubic);
    connect(fadeOut, &QPropertyAnimation::finished, tab, &QObject::deleteLater);
    fadeOut->start(QAbstractAnimation::DeleteWhenStopped);

    if (wasActive) {
        TabWidget *newActive = nullptr;

        if (index >= 0 && index < tabLayout_->count()) {
            newActive = qobject_cast<TabWidget*>(tabLayout_->itemAt(index)->widget());
        }

        if (!newActive && index - 1 >= 0) {
            newActive = qobject_cast<TabWidget*>(tabLayout_->itemAt(index - 1)->widget());
        }

        if (newActive) {
            setActiveTabSlot(newActive);
        } else {
            emit allTabsCloseTriggered();
        }
    }

    return true;
}


UI::TabWidget* UI::TabBar::closeTabSlot(const qint64 id) {
    for (auto *tab: tabs_) {
        if (tab->getFileId() == id) {
            removeTab(tab);
            return nullptr;
        }
    }
    return nullptr;
}


void UI::TabBar::setActiveTabSlot(TabWidget *tab) {
    if (tab == nullptr) {
        return;
    }

    if (activeTab_ != nullptr) {
        activeTab_->setActive(false);
    }

    activeTab_ = tab;
    activeTab_->setActive(true);

    emit setActiveTabTriggered(tab->getFileId());
}


void UI::TabBar::openTabMenuSlot(TabWidget *tab, const QPoint& localPos) {
    if (!tabMenu_) {
        tabMenu_ = new TabMenu(this);
    }

    contextTab_ = tab;
    const QPoint globalPos = tab->mapToGlobal(localPos);
    tabMenu_->move(globalPos);
    tabMenu_->exec();
}


void UI::TabBar::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasFormat("application/x-tab-id")) {
        event->acceptProposedAction();
    }
}


void UI::TabBar::dragMoveEvent(QDragMoveEvent *event) {
    if (event->mimeData()->hasFormat("application/x-tab-id")) {
        const QPoint pos = tabBar_->mapFrom(this, event->position().toPoint());
        updateDragPlaceholder(pos.x());
        dropIndicatorX_ = pos.x();
        showingDropIndicator_ = true;
        event->acceptProposedAction();
    }
}


void UI::TabBar::dragLeaveEvent(QDragLeaveEvent *event) {
    showingDropIndicator_ = false;
    dropIndicatorX_ = -1;
    if (dropOverlay_) { dropOverlay_->clear(); }
    QWidget::dragLeaveEvent(event);
}


void UI::TabBar::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (!showingDropIndicator_ || dropIndicatorX_ < 0 || !tabBar_) { return; }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPoint marker = tabBar_->mapTo(this, QPoint(dropIndicatorX_, 0));
    const QColor accent(55, 139, 239);
    painter.setPen(Qt::NoPen);
    painter.setBrush(accent);
    painter.drawRoundedRect(QRectF(marker.x() - 1.5, 3.0, 3.0, height() - 6.0), 1.5, 1.5);
    painter.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 48));
    painter.drawRoundedRect(QRectF(marker.x() - 5.0, 5.0, 10.0, height() - 10.0), 5.0, 5.0);
}


void UI::TabBar::dropEvent(QDropEvent *event) {
    showingDropIndicator_ = false;
    dropIndicatorX_ = -1;
    if (dropOverlay_) { dropOverlay_->clear(); }
    handleDrop(event, tabBar_->mapFrom(this, event->position().toPoint()));
}


bool UI::TabBar::eventFilter(QObject *obj, QEvent *event) {
    if (obj == tabBar_ && event->type() == QEvent::Resize && dropOverlay_) {
        dropOverlay_->setGeometry(tabBar_->rect());
        if (showingDropIndicator_) { dropOverlay_->raise(); }
    }
    if (obj == scrollArea_->viewport()) {
        if (event->type() == QEvent::DragEnter || event->type() == QEvent::DragMove) {
            auto *dragEvent = static_cast<QDragMoveEvent*>(event);
            if (dragEvent->mimeData()->hasFormat("application/x-tab-id")) {
                const QPoint pos = tabBar_->mapFrom(scrollArea_->viewport(), dragEvent->position().toPoint());
                updateDragPlaceholder(pos.x());
                dropIndicatorX_ = pos.x();
                showingDropIndicator_ = true;
                dragEvent->acceptProposedAction();
                return true;
            }
        }
        if (event->type() == QEvent::DragLeave) {
            showingDropIndicator_ = false;
            dropIndicatorX_ = -1;
            if (dropOverlay_) { dropOverlay_->clear(); }
            return true;
        }

        if (event->type() == QEvent::Drop) {
            auto *drop = static_cast<QDropEvent*>(event);
            showingDropIndicator_ = false;
            dropIndicatorX_ = -1;
            if (dropOverlay_) { dropOverlay_->clear(); }
            handleDrop(drop, tabBar_->mapFrom(scrollArea_->viewport(), drop->position().toPoint()));
            return drop->isAccepted();
        }
    }

    return QWidget::eventFilter(obj, event);
}


void UI::TabBar::handleDrop(QDropEvent *event, const QPoint& position) {
    if (!event->mimeData()->hasFormat("application/x-tab-id")) { return; }

    const qint64 fileId = event->mimeData()->data("application/x-tab-id").toLongLong();
    const quintptr sourceWindowPtr = event->mimeData()->data("application/x-window-id").toULongLong();
    const quintptr targetWindowPtr = reinterpret_cast<quintptr>(window());

    if (sourceWindowPtr != targetWindowPtr) {
        event->acceptProposedAction();
        return;
    }

    TabWidget *tab = nullptr;
    for (auto *candidate: tabs_) {
        if (candidate->getFileId() == fileId) {
            tab = candidate;
            break;
        }
    }

    if (!tab) {
        return;
    }

    if (draggedTab_ == tab && dragPlaceholder_) {
        int targetIndex = placeholderIndex();
        targetIndex = qBound(0, targetIndex, tabs_.size() - 1);
        tabLayout_->removeWidget(dragPlaceholder_);
        dragPlaceholder_->deleteLater();
        dragPlaceholder_ = nullptr;
        draggedTab_.clear();
        tab->show();
        tabs_.removeOne(tab);
        tabs_.insert(qBound(0, targetIndex, tabs_.size()), tab);
        const int plusIndex = tabLayout_->indexOf(plusButton_);
        tabLayout_->insertWidget(qMin(targetIndex, plusIndex), tab);
        tabLayout_->invalidate();
        tabLayout_->activate();
        event->acceptProposedAction();
        return;
    }

    int targetIndex = 0;
    for (auto *candidate: tabs_) {
        if (candidate == tab) { continue; }
        if (position.x() >= candidate->geometry().center().x()) {
            ++targetIndex;
        }
    }

    reorderTab(tab, targetIndex);
    event->acceptProposedAction();
}


void UI::TabBar::reorderTab(TabWidget *tab, int targetIndex) {
    const int sourceIndex = tabs_.indexOf(tab);
    if (sourceIndex < 0) { return; }

    targetIndex = qBound(0, targetIndex, tabs_.size() - 1);
    if (sourceIndex == targetIndex) { return; }

    // Animate tabs from their previous positions after reordering.
    QHash<TabWidget*, QRect> oldGeometries;
    for (auto *item: tabs_) {
        if (item) { oldGeometries.insert(item, item->geometry()); }
    }

    tabs_.move(sourceIndex, targetIndex);
    tabLayout_->removeWidget(tab);
    tabLayout_->insertWidget(targetIndex, tab);
    tabLayout_->invalidate();
    tabLayout_->activate();

    auto *group = new QParallelAnimationGroup(this);
    for (auto *item: tabs_) {
        if (!item || !oldGeometries.contains(item)) { continue; }
        const QRect targetGeometry = item->geometry();
        const QRect oldGeometry = oldGeometries.value(item);
        if (oldGeometry == targetGeometry) { continue; }

        item->setGeometry(oldGeometry);
        auto *move = new QPropertyAnimation(item, "geometry", group);
        move->setDuration(230);
        move->setStartValue(oldGeometry);
        move->setEndValue(targetGeometry);
        move->setEasingCurve(QEasingCurve::OutCubic);
        group->addAnimation(move);
    }
    if (group->animationCount() > 0) {
        group->start(QAbstractAnimation::DeleteWhenStopped);
    } else {
        group->deleteLater();
    }

    if (activeTab_) {
        setActiveTabSlot(activeTab_);
    }
}


void UI::TabBar::beginTabDrag(TabWidget *tab) {
    if (!tab || dragPlaceholder_) { return; }
    const int index = tabs_.indexOf(tab);
    if (index < 0) { return; }

    draggedTab_ = tab;
    dragSourceIndex_ = index;
    dragPlaceholder_ = new QFrame(tabBar_);
    dragPlaceholder_->setObjectName(QStringLiteral("TabDragPlaceholder"));
    dragPlaceholder_->setFixedSize(tab->size());
    dragPlaceholder_->setObjectName(QStringLiteral("TabDragPlaceholder"));

    const int layoutIndex = tabLayout_->indexOf(tab);
    tabLayout_->removeWidget(tab);
    tabLayout_->insertWidget(qMax(0, layoutIndex), dragPlaceholder_);
    tab->hide();
    tabLayout_->invalidate();
    tabLayout_->activate();
}


int UI::TabBar::placeholderIndex() const {
    if (!dragPlaceholder_) { return dragSourceIndex_; }
    int index = 0;
    for (int i = 0; i < tabLayout_->count(); ++i) {
        QWidget *widget = tabLayout_->itemAt(i)->widget();
        if (widget == dragPlaceholder_) { return index; }
        if (qobject_cast<TabWidget*>(widget)) { ++index; }
    }
    return index;
}


void UI::TabBar::updateDragPlaceholder(int x) {
    if (!dragPlaceholder_) { return; }
    int targetLayoutIndex = 0;
    for (int i = 0; i < tabLayout_->count(); ++i) {
        QWidget *widget = tabLayout_->itemAt(i)->widget();
        if (!widget || widget == dragPlaceholder_ || widget == plusButton_) { continue; }
        if (x < widget->geometry().center().x()) { break; }
        ++targetLayoutIndex;
    }

    const int currentLayoutIndex = tabLayout_->indexOf(dragPlaceholder_);
    if (currentLayoutIndex == targetLayoutIndex) { return; }

    QHash<QWidget*, QRect> oldGeometries;
    for (int i = 0; i < tabLayout_->count(); ++i) {
        QWidget *widget = tabLayout_->itemAt(i)->widget();
        if (widget && widget != dragPlaceholder_) { oldGeometries.insert(widget, widget->geometry()); }
    }
    tabLayout_->removeWidget(dragPlaceholder_);
    const int plusIndex = tabLayout_->indexOf(plusButton_);
    tabLayout_->insertWidget(qBound(0, targetLayoutIndex, qMax(0, plusIndex)), dragPlaceholder_);
    tabLayout_->invalidate();
    tabLayout_->activate();

    auto *group = new QParallelAnimationGroup(this);
    for (auto it = oldGeometries.cbegin(); it != oldGeometries.cend(); ++it) {
        QWidget *widget = it.key();
        if (!widget || !widget->isVisible()) { continue; }
        const QRect target = widget->geometry();
        if (target == it.value()) { continue; }
        widget->setGeometry(it.value());
        auto *animation = new QPropertyAnimation(widget, "geometry", group);
        animation->setDuration(150);
        animation->setStartValue(it.value());
        animation->setEndValue(target);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        group->addAnimation(animation);
    }
    if (group->animationCount()) { group->start(QAbstractAnimation::DeleteWhenStopped); } else { group->deleteLater(); }
}


void UI::TabBar::finishTabDrag(TabWidget *tab, Qt::DropAction action) {
    if (!tab || draggedTab_ != tab || !dragPlaceholder_) { return; }
    // Restore the source tab when this bar rejects the drop.
    if (dragPlaceholder_) {
        const int index = placeholderIndex();
        tabLayout_->removeWidget(dragPlaceholder_);
        dragPlaceholder_->deleteLater();
        dragPlaceholder_ = nullptr;
        tab->show();
        const int plusIndex = tabLayout_->indexOf(plusButton_);
        tabLayout_->insertWidget(qBound(0, index, qMax(0, plusIndex)), tab);
        tabLayout_->invalidate();
        tabLayout_->activate();
    }
    draggedTab_.clear();
    dragSourceIndex_ = -1;
    Q_UNUSED(action);
}


void UI::TabBar::createPlusButton() {
    plusButton_ = new QPushButton("+", tabBar_);
    constexpr auto sizeW = 32;
    plusButton_->setFixedWidth(sizeW);
    plusButton_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    plusButton_->setObjectName(QStringLiteral("PlusButtonTab"));

    connect(plusButton_, &QPushButton::clicked, this, [this]() {
        createTabSlot();
    });
}


void UI::TabBar::createTabSlot() {
    auto *tab = new TabWidget(this);

    const auto plusIndex = tabLayout_->indexOf(plusButton_);
    tabLayout_->insertWidget(plusIndex, tab);

    tab->startRename();

    connect(tab, &TabWidget::renameTriggered, this,
            [this, tab](DocumentId, const QString& newName) {
                emit createTabTriggered(newName);
                tabLayout_->removeWidget(tab);
                tab->deleteLater();
            });

    connect(tab, &TabWidget::cancelRenameTriggered, this,
            [this, tab]() {
                tabLayout_->removeWidget(tab);
                tab->deleteLater();
            });
}


void UI::TabBar::changeEvent(QEvent *e) {
    if (e && e->type() == QEvent::LanguageChange) {
        translate();
    }
    QWidget::changeEvent(e);
}


void UI::TabBar::translate() const {
    if (plusButton_) {
        plusButton_->setToolTip(UI::TabBar::tr("Create new file"));
    }
}
