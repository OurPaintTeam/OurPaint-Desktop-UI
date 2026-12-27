#include "TabPanelWidget.h"

#include <QAction>
#include <QApplication>
#include <QButtonGroup>
#include <QCursor>
#include <QEasingCurve>
#include <QEvent>
#include <QHBoxLayout>
#include <QHash>
#include <QMouseEvent>
#include <QParallelAnimationGroup>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QWheelEvent>

#include "../../Actions/ActionCatalog.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/TabMetrics.h"
#include "../../Appearance/Metrics/TimingMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#include "../../Menus/BaseMenu.h"
#include "../../Windows/WindowPlatform.h"
#include "../Panels/DocumentConfirmationPanel.h"
#include "DocumentTabWidget.h"

namespace {
class TabViewport final : public QScrollArea {
public:
    explicit TabViewport(QWidget *parent) : QScrollArea(parent) {
        UI::assignObjectName(*this, QStringLiteral("ui.tabs.viewport"));
        setFrameShape(QFrame::NoFrame);
        setFocusPolicy(Qt::NoFocus);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
        setMaximumWidth(UI::Metrics::Geometry::ZERO_SIZE);
        auto *strip = new QWidget;
        UI::assignObjectName(*strip, QStringLiteral("ui.tabs.strip"));
        setWidget(strip);
        strip->installEventFilter(this);
        strip->setAutoFillBackground(false);
        viewport()->setAutoFillBackground(false);
        setAutoFillBackground(false);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override {
        if (watched == widget() && event->type() == QEvent::Resize) {
            setMaximumWidth(widget()->width());
        }
        return QScrollArea::eventFilter(watched, event);
    }

    void wheelEvent(QWheelEvent *event) override {
        auto *bar = horizontalScrollBar();
        const auto delta = event->angleDelta();
        const int pixels = event->pixelDelta().y();
        if (bar->maximum() > 0 && (pixels || delta.y())) {
            bar->setValue(bar->value() - (pixels ? pixels : delta.y()));
            event->accept();
            return;
        }
        QScrollArea::wheelEvent(event);
    }
};
}  // namespace

UI::TabPanelWidget::TabPanelWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::DocumentTabsBackground, parent), buttonGroup_(new QButtonGroup(this)) {
    setWidgetName(*this, WidgetName::DocumentTabs);
    setFixedHeight(Metrics::Tabs::DOCUMENT_TABS_HEIGHT);
    buttonGroup_->setExclusive(true);

    auto *row = new QHBoxLayout;
    row->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Tabs::DOCUMENT_TABS_RIGHT_INSET,
                            Metrics::Geometry::ZERO_INSET);
    row->setSpacing(Metrics::Geometry::ZERO_SPACING);
    tabViewport_ = new TabViewport(this);
    tabsLayout_ = new QHBoxLayout(tabViewport_->widget());
    tabsLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    tabsLayout_->setSpacing(Metrics::Tabs::DOCUMENT_TAB_SPACING);
    tabsLayout_->setSizeConstraint(QLayout::SetFixedSize);
    row->addWidget(tabViewport_, 1);
    tabViewport_->viewport()->installEventFilter(this);

    addTabSpacing_ = new QWidget(this);
    assignObjectName(*addTabSpacing_, QStringLiteral("ui.tabs.addButtonSpacing"));
    addTabSpacing_->setFixedWidth(Metrics::Geometry::ZERO_SIZE);
    addTabSpacing_->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Ignored);
    row->addWidget(addTabSpacing_);

    addTabButton_ = new ToolButton(ButtonName::NewDocumentTab, this);
    addTabButton_->setFixedSize(Metrics::Tabs::DOCUMENT_TABS_HEIGHT, Metrics::Tabs::DOCUMENT_TAB_INACTIVE_HEIGHT);
    addTabButton_->setProperty("uiCreateTabButton", true);
    addTabButton_->setFocusPolicy(Qt::NoFocus);
    row->addWidget(addTabButton_, 0, Qt::AlignBottom);
    row->addStretch();
    contentLayout()->addLayout(row);

    connect(addTabButton_, &QToolButton::clicked, this, &TabPanelWidget::beginNewDocumentTab);
}

int UI::TabPanelWidget::collapseHeight() const { return maximumHeight(); }

void UI::TabPanelWidget::setCollapseHeight(const int height) {
    const int boundedHeight = qMax(Metrics::Geometry::ZERO_SIZE, qMin(height, Metrics::Tabs::DOCUMENT_TABS_HEIGHT));
    setMinimumHeight(Metrics::Geometry::ZERO_SIZE);
    setMaximumHeight(boundedHeight);
    addTabButton_->setMinimumHeight(Metrics::Geometry::ZERO_SIZE);
    addTabButton_->setMaximumHeight(qMin(boundedHeight, Metrics::Tabs::DOCUMENT_TAB_INACTIVE_HEIGHT));
}

void UI::TabPanelWidget::restoreExpandedHeightConstraints() {
    setFixedHeight(Metrics::Tabs::DOCUMENT_TABS_HEIGHT);
    addTabButton_->setFixedHeight(Metrics::Tabs::DOCUMENT_TAB_INACTIVE_HEIGHT);
}

void UI::TabPanelWidget::setDocumentTabCreationEnabled(const bool enabled) { addTabButton_->setEnabled(enabled); }

void UI::TabPanelWidget::setDocumentTabCreationVisible(const bool visible) { addTabButton_->setVisible(visible); }

UI::DocumentTabWidget *UI::TabPanelWidget::addDocumentTab(const DocumentInfo &document) {
    if (document.id == 0) {
        return nullptr;
    }
    for (auto *tab : tabs_) {
        if (tab->document().id == document.id) {
            setActiveTab(tab);
            return tab;
        }
    }
    return createTabWidget(document);
}

void UI::TabPanelWidget::createDocumentTab(const DocumentInfo &document) {
    if (document.id == 0) {
        return;
    }
    if (pendingNewTab_) {
        DocumentTabWidget *tab = pendingNewTab_;
        pendingNewTab_ = nullptr;
        tab->setDocumentInfo(document);
        if (activeTab_ == tab) {
            emit activeTabChanged(tab);
        } else {
            setActiveTab(tab);
        }
        return;
    }
    addDocumentTab(document);
}

void UI::TabPanelWidget::updateDocumentTabInfo(const DocumentInfo &document) {
    for (auto *tab : tabs_) {
        if (tab->document().id == document.id) {
            tab->setDocumentInfo(document);
            return;
        }
    }
}

void UI::TabPanelWidget::renameDocumentTab(const DocumentID documentId, const QString &newName) {
    for (auto *tab : tabs_) {
        if (tab->document().id == documentId) {
            tab->setDocumentName(newName);
            revealActiveTab();
            return;
        }
    }
}

void UI::TabPanelWidget::closeDocumentTab(const DocumentID documentId) {
    for (auto *tab : tabs_) {
        if (tab->document().id == documentId) {
            removeTabWidget(tab);
            return;
        }
    }
}

#ifndef OURPAINT_WASM
void UI::TabPanelWidget::requestDocumentDetach(const DocumentID documentId) {
    if (documentId == 0) {
        return;
    }
    for (auto *tab : tabs_) {
        if (tab->document().id == documentId) {
            emit documentDetachRequested(documentId);
            return;
        }
    }
}
#endif

void UI::TabPanelWidget::setActiveTab(DocumentTabWidget *tab) {
    if (!tab || !tabs_.contains(tab) || activeTab_ == tab) {
        return;
    }
    if (activeTab_) {
        activeTab_->setActive(false);
    }
    activeTab_ = tab;
    tab->setActive(true);
    revealActiveTab();
    emit activeTabChanged(tab);
}

bool UI::TabPanelWidget::activateDocumentTab(const DocumentID documentId) {
    if (documentId == 0) {
        return false;
    }
    for (DocumentTabWidget *tab : tabs_) {
        if (tab->document().id == documentId) {
            setActiveTab(tab);
            return activeTab_ == tab;
        }
    }
    return false;
}

UI::DocumentTabWidget *UI::TabPanelWidget::activeTab() const { return activeTab_; }

void UI::TabPanelWidget::revealActiveTab() {
    if (revealPending_) {
        return;
    }
    revealPending_ = true;
    QTimer::singleShot(0, this, [this] {
        revealPending_ = false;
        if (activeTab_
#ifndef OURPAINT_WASM
            && !draggedTab_
#endif
        ) {
            tabViewport_->ensureWidgetVisible(activeTab_, 0, 0);
        }
    });
}

bool UI::TabPanelWidget::eventFilter(QObject *watched, QEvent *event) {
    if (event && event->type() == QEvent::Resize && watched == tabViewport_->viewport()) {
        revealActiveTab();
    }
#ifndef OURPAINT_WASM
    if (!draggedTab_ || !event || watched == draggedTab_->nameButton()) {
        return ThemePanelWidget::eventFilter(watched, event);
    }

    if ((event->type() == QEvent::WindowDeactivate && watched == window()) || (event->type() == QEvent::Hide && watched == this)) {
        dockDraggedTab();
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
#endif
    return ThemePanelWidget::eventFilter(watched, event);
}

UI::DocumentTabWidget *UI::TabPanelWidget::createTabWidget(const DocumentInfo &document) {
    auto *tab = new DocumentTabWidget(document, tabViewport_->widget());
    tabs_.append(tab);
    buttonGroup_->addButton(tab->nameButton());
    rebuildTabStripLayout();
    tab->show();

    connect(tab, &DocumentTabWidget::activated, this, &TabPanelWidget::setActiveTab);
    connect(tab, &DocumentTabWidget::dragMoved, this, &TabPanelWidget::handleTabDragMoved);
    connect(tab, &DocumentTabWidget::dragFinished, this, &TabPanelWidget::handleTabDragFinished);
    connect(tab, &DocumentTabWidget::contextMenuRequested, this, &TabPanelWidget::showTabContextMenu);
    connect(tab, &DocumentTabWidget::nameSubmitted, this, [this](const DocumentID documentId, const QString &name) {
        if (documentId == 0) {
            emit documentCreationRequested(name);
            return;
        }
        emit documentRenameRequested(documentId, name);
    });
    connect(tab, &DocumentTabWidget::renameCanceled, this, [this, tab](const DocumentID documentId) {
        if (documentId == 0) {
            removeTabWidget(tab);
            return;
        }
        tab->cancelRename();
    });
    connect(tab, &DocumentTabWidget::closeRequested, this, [this, tab](const DocumentID documentId) {
        if (documentId == 0) {
            removeTabWidget(tab);
            return;
        }
        emit documentCloseRequested(documentId);
    });

    setActiveTab(tab);
    return tab;
}

void UI::TabPanelWidget::beginNewDocumentTab() {
    if (pendingNewTab_) {
        return;
    }

    pendingNewTab_ = createTabWidget(DocumentInfo{});
    pendingNewTab_->beginRename();
    revealActiveTab();
}

void UI::TabPanelWidget::showDeleteConfirmation(const DocumentInfo &document) {
    if (!deleteConfirmationPanel_ || !deleteConfirmationPanel_->isVisible()) {
        deleteConfirmationPanel_ = new DocumentConfirmationPanel(DocumentConfirmationPanel::Operation::Delete, document, this);
        connect(deleteConfirmationPanel_, &DocumentConfirmationPanel::confirmed, this, &TabPanelWidget::documentDeleteRequested);
    }
    deleteConfirmationPanel_->present();
}

enum class UI::TabPanelWidget::TabContextAction {
    Rename,
    Delete,
    Close,
    CloseOthers,
    CloseLeft,
    CloseRight,
    CloseAll,
#ifndef OURPAINT_WASM
    Detach,
#endif
};

void UI::TabPanelWidget::showTabContextMenu(DocumentTabWidget *tab, const QPoint &globalPosition) {
    if (!tab || !tabs_.contains(tab) || tab == pendingNewTab_ || tab->document().id == 0) {
        return;
    }
    buildTabContextMenu(*tab)->popup(globalPosition);
}

UI::BaseMenu *UI::TabPanelWidget::buildTabContextMenu(DocumentTabWidget &tab) {
    auto *menu = new BaseMenu(this);
    setWidgetName(*menu, WidgetName::TabContextMenu);
    menu->setProperty("uiTabContextMenu", true);
    const QPointer<DocumentTabWidget> tabGuard(&tab);
    const auto addAction = [this, menu, tabGuard, documentId = tab.document().id](const TextId textId, const TabContextAction command,
                                                                                  const bool enabled = true) {
        auto *action = menu->addAction(QString());
        TranslationManager::instance().registerActionText(*action, textId);
        action->setEnabled(enabled);
        connect(action, &QAction::triggered, this, [this, tabGuard, documentId, command] { handleTabContextAction(command, tabGuard, documentId); });
        return action;
    };

    const qsizetype contextIndex = tabs_.indexOf(&tab);
    addAction(TextId::TabRename, TabContextAction::Rename);
    menu->addSeparator();
    addAction(TextId::TabDelete, TabContextAction::Delete);
    addAction(TextId::TabClose, TabContextAction::Close);
    menu->addSeparator();
    addAction(TextId::TabCloseOthers, TabContextAction::CloseOthers, tabs_.size() > 1);
    addAction(TextId::TabCloseLeft, TabContextAction::CloseLeft, contextIndex > 0);
    addAction(TextId::TabCloseRight, TabContextAction::CloseRight, contextIndex >= 0 && contextIndex < tabs_.size() - 1);
    addAction(TextId::TabCloseAll, TabContextAction::CloseAll);
#ifndef OURPAINT_WASM
    menu->addSeparator();
    auto *detachAction = addAction(TextId::TabDetach, TabContextAction::Detach);
    assignObjectName(*detachAction, actionObjectName(ActionId::DetachDocument));
#endif

    connect(menu, &QMenu::aboutToHide, menu, &QObject::deleteLater);
    return menu;
}

void UI::TabPanelWidget::handleTabContextAction(const TabContextAction action, QPointer<DocumentTabWidget> tab, const DocumentID documentId) {
    if (!tab || !tabs_.contains(tab.data())) {
        return;
    }
#ifndef OURPAINT_WASM
    if (action == TabContextAction::Detach) {
        requestDocumentDetach(documentId);
        return;
    }
#endif
    setActiveTab(tab.data());
    if (action == TabContextAction::Rename) {
        tab->beginRename();
        return;
    }
    if (action == TabContextAction::Delete) {
        showDeleteConfirmation(tab->document());
        return;
    }
    if (action == TabContextAction::Close) {
        emit documentCloseRequested(documentId);
        return;
    }

    // A close handler can change the tabs synchronously, so collect every ID before emitting.
    const auto documentIdsToClose = tabContextCloseTargets(action, tabs_.indexOf(tab.data()));
    for (const DocumentID id : documentIdsToClose) {
        emit documentCloseRequested(id);
    }
}

QVector<UI::DocumentID> UI::TabPanelWidget::tabContextCloseTargets(const TabContextAction action, const qsizetype selectedTabIndex) const {
    QVector<DocumentID> documentIds;
    for (qsizetype index = 0; index < tabs_.size(); ++index) {
        const bool closeTab = action == TabContextAction::CloseAll || (action == TabContextAction::CloseOthers && index != selectedTabIndex) ||
                              (action == TabContextAction::CloseLeft && index < selectedTabIndex) ||
                              (action == TabContextAction::CloseRight && index > selectedTabIndex);
        const DocumentID id = tabs_.at(index)->document().id;
        if (closeTab && id != 0) {
            documentIds.append(id);
        }
    }
    return documentIds;
}

void UI::TabPanelWidget::reorderTab(DocumentTabWidget *tab, const int globalX) {
    const int currentIndex = tabs_.indexOf(tab);
    if (currentIndex < 0 || tab == pendingNewTab_) {
        return;
    }

    int targetIndex = 0;
    for (const auto *otherTab : tabs_) {
        if (otherTab == tab) {
            continue;
        }
        const int centerX = otherTab->mapToGlobal(otherTab->rect().center()).x();
        if (globalX > centerX) {
            ++targetIndex;
        } else {
            break;
        }
    }

    if (targetIndex == currentIndex) {
        return;
    }

    stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = captureTabStripGeometries();

    tabs_.move(currentIndex, targetIndex);
    rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(tabs_.size() + 1);
    for (auto *currentTab : tabs_) {
        if (currentTab != tab) {
            animatedWidgets.append(currentTab);
        }
    }
    animatedWidgets.append(addTabButton_);
    animateTabStripShift(startingGeometries, animatedWidgets, tab);
}

void UI::TabPanelWidget::handleTabDragMoved(DocumentTabWidget *tab, const QPoint &globalPosition, const bool detached) {
#ifdef OURPAINT_WASM
    Q_UNUSED(detached);
    setActiveTab(tab);
    reorderTab(tab, globalPosition.x());
#else
    if (!dragStartIndex_) {
        dragStartIndex_ = tabs_.indexOf(tab);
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

void UI::TabPanelWidget::handleTabDragFinished(DocumentTabWidget *tab, const QPoint &globalPosition, const bool detached) {
#ifdef OURPAINT_WASM
    Q_UNUSED(tab);
    Q_UNUSED(globalPosition);
    Q_UNUSED(detached);
#else
    if (!detached) {
        dragStartIndex_.reset();
        setActiveTab(tab);
        return;
    }
    if (draggedTab_ != tab) {
        dragStartIndex_.reset();
        return;
    }

    updateDetachedTabDrag(globalPosition);
    if (isDockPosition(globalPosition)) {
        dockDraggedTab();
        setActiveTab(tab);
        return;
    }
    detachDraggedTab();
#endif
}

#ifndef OURPAINT_WASM
void UI::TabPanelWidget::startDetachedTabDrag(DocumentTabWidget *tab, const QPoint &globalPosition) {
    if (!tab || tab == pendingNewTab_ || draggedTab_) {
        return;
    }

    const int layoutIndex = tabsLayout_->indexOf(tab);
    if (layoutIndex < 0) {
        return;
    }

    stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = captureTabStripGeometries();
    draggedTab_ = tab;
    draggedTabStripHeightPinned_ = true;
    tab->hide();
    rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(tabs_.size());
    for (auto *currentTab : tabs_) {
        if (currentTab != tab) {
            animatedWidgets.append(currentTab);
        }
    }
    animatedWidgets.append(addTabButton_);
    animateTabStripShift(startingGeometries, animatedWidgets, tab);

    floatingPreview_ = new DocumentTabWidget(tab->document(), this);
    setWidgetName(*floatingPreview_, WidgetName::FloatingDocumentTabPreview);
    floatingPreview_->setHasLeftTab(tabs_.indexOf(tab) > 0);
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
    if (QApplication::instance()) {
        QApplication::instance()->installEventFilter(this);
    }
}

void UI::TabPanelWidget::updateDetachedTabDrag(const QPoint &globalPosition) {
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

    int targetIndex = 0;
    for (const auto *otherTab : tabs_) {
        if (otherTab == draggedTab_) {
            continue;
        }
        const int centerX = otherTab->mapToGlobal(otherTab->rect().center()).x();
        if (globalPosition.x() > centerX) {
            ++targetIndex;
        } else {
            break;
        }
    }
    moveDetachedPlaceholder(targetIndex);
}

void UI::TabPanelWidget::moveDetachedPlaceholder(const int targetIndex) {
    const int currentIndex = tabs_.indexOf(draggedTab_);
    if (currentIndex < 0 || targetIndex < 0 || targetIndex >= tabs_.size()) {
        return;
    }

    if (currentIndex == targetIndex && tabPlaceholder_) {
        return;
    }

    stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = captureTabStripGeometries();
    if (!tabPlaceholder_) {
        tabPlaceholder_ = new QWidget(tabViewport_->widget());
        setWidgetName(*tabPlaceholder_, WidgetName::DocumentTabDragPlaceholder);
        tabPlaceholder_->setFixedSize(draggedTab_->size());
        tabPlaceholder_->setAttribute(Qt::WA_TransparentForMouseEvents);
    }
    if (currentIndex != targetIndex) {
        tabs_.move(currentIndex, targetIndex);
    }
    tabPlaceholder_->show();
    rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(tabs_.size());
    for (auto *tab : tabs_) {
        if (tab != draggedTab_) {
            animatedWidgets.append(tab);
        }
    }
    animatedWidgets.append(addTabButton_);
    animateTabStripShift(startingGeometries, animatedWidgets, draggedTab_);
}

void UI::TabPanelWidget::removeDetachedPlaceholder() {
    if (!tabPlaceholder_) {
        return;
    }

    stopReorderAnimation();
    const QHash<QWidget *, QRect> startingGeometries = captureTabStripGeometries();
    tabsLayout_->removeWidget(tabPlaceholder_);
    tabPlaceholder_->deleteLater();
    tabPlaceholder_ = nullptr;
    rebuildTabStripLayout();

    QVector<QWidget *> animatedWidgets;
    animatedWidgets.reserve(tabs_.size());
    for (auto *tab : tabs_) {
        if (tab != draggedTab_) {
            animatedWidgets.append(tab);
        }
    }
    animatedWidgets.append(addTabButton_);
    animateTabStripShift(startingGeometries, animatedWidgets, draggedTab_);
}

void UI::TabPanelWidget::clearFloatingPreview() {
    stopFloatingPositionAnimation();
    if (QApplication::instance()) {
        QApplication::instance()->removeEventFilter(this);
    }
    delete floatingPreview_;
    floatingPreview_ = nullptr;
}

void UI::TabPanelWidget::dockDraggedTab() {
    if (!draggedTab_) {
        return;
    }

    dragStartIndex_.reset();
    clearFloatingPreview();

    if (tabPlaceholder_) {
        tabsLayout_->removeWidget(tabPlaceholder_);
        tabPlaceholder_->deleteLater();
        tabPlaceholder_ = nullptr;
    }
    draggedTab_->show();
    draggedTab_->nameButton()->setDown(false);
    draggedTab_ = nullptr;
    rebuildTabStripLayout();
    draggedTabStripHeightPinned_ = false;
    tabViewport_->widget()->setMinimumHeight(Metrics::Geometry::ZERO_SIZE);
    revealActiveTab();
}

void UI::TabPanelWidget::detachDraggedTab() {
    if (!draggedTab_) {
        return;
    }

    const DocumentID documentId = draggedTab_->document().id;
    stopReorderAnimation();
    // Restore the source before dispatch. The host may confirm synchronously.
    const qsizetype currentIndex = tabs_.indexOf(draggedTab_);
    if (currentIndex >= 0 && dragStartIndex_ && *dragStartIndex_ >= 0 && *dragStartIndex_ < tabs_.size()) {
        tabs_.move(currentIndex, *dragStartIndex_);
    }
    dockDraggedTab();
    requestDocumentDetach(documentId);
}
#endif

void UI::TabPanelWidget::rebuildTabStripLayout() {
    while (tabsLayout_->count() > 0) {
        QLayoutItem *item = tabsLayout_->takeAt(0);
        delete item;
    }

    for (int index = 0; index < tabs_.size(); ++index) {
        auto *tab = tabs_.at(index);
        tab->setHasLeftTab(index > 0);
#ifndef OURPAINT_WASM
        if (tab == draggedTab_) {
            if (tabPlaceholder_) {
                tabsLayout_->addWidget(tabPlaceholder_);
            }
            continue;
        }
#endif
        tabsLayout_->addWidget(tab, 0, Qt::AlignBottom);
    }

    updateAddTabSpacing();
    tabsLayout_->invalidate();
    tabsLayout_->activate();
#ifndef OURPAINT_WASM
    if (draggedTabStripHeightPinned_) {
        tabViewport_->widget()->setMinimumHeight(Metrics::Tabs::DOCUMENT_TABS_HEIGHT);
    }
#endif
    contentLayout()->invalidate();
    contentLayout()->activate();
}

void UI::TabPanelWidget::updateAddTabSpacing() {
    addTabSpacing_->setFixedWidth(tabs_.isEmpty() ? Metrics::Geometry::ZERO_SIZE : Metrics::Tabs::DOCUMENT_TAB_SPACING);
}

#ifndef OURPAINT_WASM
void UI::TabPanelWidget::moveFloatingPreview(const QPoint &globalPosition) {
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

bool UI::TabPanelWidget::isDockPosition(const QPoint &globalPosition) const { return isVisible() && rect().contains(mapFromGlobal(globalPosition)); }
#endif

void UI::TabPanelWidget::stopReorderAnimation() {
    if (!reorderAnimation_) {
        return;
    }
    reorderAnimation_->stop();
    reorderAnimation_->deleteLater();
    reorderAnimation_ = nullptr;
    // An interrupted animation leaves the widgets at intermediate positions.
    tabsLayout_->invalidate();
    tabsLayout_->activate();
    contentLayout()->invalidate();
    contentLayout()->activate();
}

#ifndef OURPAINT_WASM
void UI::TabPanelWidget::stopFloatingPositionAnimation() {
    if (!floatingPositionAnimation_) {
        return;
    }
    floatingPositionAnimation_->stop();
    floatingPositionAnimation_->deleteLater();
    floatingPositionAnimation_ = nullptr;
}
#endif

QHash<QWidget *, QRect> UI::TabPanelWidget::captureTabStripGeometries() const {
    QHash<QWidget *, QRect> geometries;
    for (auto *tab : tabs_) {
        if (!tab->isHidden()) {
            geometries.insert(tab, tab->geometry());
        }
    }
    if (addTabButton_) {
        geometries.insert(addTabButton_, addTabButton_->geometry());
    }
    return geometries;
}

void UI::TabPanelWidget::animateTabStripShift(const QHash<QWidget *, QRect> &startingGeometries, const QVector<QWidget *> &animatedWidgets,
                                              QWidget *excludedWidget) {
    auto *animationGroup = new QParallelAnimationGroup(this);
    for (auto *widget : animatedWidgets) {
        if (!widget || widget == excludedWidget || !startingGeometries.contains(widget)) {
            continue;
        }

        const QRect startingGeometry = startingGeometries.value(widget);
        const QRect targetGeometry = widget->geometry();
        if (startingGeometry == targetGeometry) {
            continue;
        }

        widget->setGeometry(startingGeometry);
        auto *animation = new QPropertyAnimation(widget, "geometry", animationGroup);
        animation->setDuration(Metrics::Timing::DOCUMENT_TAB_REORDER_ANIMATION_MS);
        animation->setStartValue(startingGeometry);
        animation->setEndValue(targetGeometry);
        animation->setEasingCurve(QEasingCurve::OutCubic);
        animationGroup->addAnimation(animation);
    }

    if (animationGroup->animationCount() == 0) {
        animationGroup->deleteLater();
        return;
    }

    reorderAnimation_ = animationGroup;
    connect(animationGroup, &QParallelAnimationGroup::finished, this, [this, animationGroup]() {
        if (reorderAnimation_ == animationGroup) {
            reorderAnimation_ = nullptr;
        }
        animationGroup->deleteLater();
    });
    animationGroup->start();
}

void UI::TabPanelWidget::removeTabWidget(DocumentTabWidget *tab) {
    const int index = tabs_.indexOf(tab);
    if (index < 0) {
        return;
    }

    stopReorderAnimation();
#ifndef OURPAINT_WASM
    dragStartIndex_.reset();
    if (draggedTab_ == tab) {
        clearFloatingPreview();
        if (tabPlaceholder_) {
            tabsLayout_->removeWidget(tabPlaceholder_);
            tabPlaceholder_->deleteLater();
            tabPlaceholder_ = nullptr;
        }
        draggedTab_ = nullptr;
        draggedTabStripHeightPinned_ = false;
    }
#endif

    buttonGroup_->removeButton(tab->nameButton());
    tabsLayout_->removeWidget(tab);
    tabs_.removeAt(index);
    if (pendingNewTab_ == tab) {
        pendingNewTab_ = nullptr;
    }
    const bool removedActiveTab = activeTab_ == tab;
    if (removedActiveTab) {
        activeTab_ = nullptr;
    }
    tab->hide();
    tab->deleteLater();
    rebuildTabStripLayout();

    if (!activeTab_ && !tabs_.isEmpty()) {
        setActiveTab(tabs_.at(qMin(index, tabs_.size() - 1)));
    }
    if (tabs_.isEmpty()) {
        if (removedActiveTab) {
            emit activeTabChanged(nullptr);
        }
        emit documentTabsEmpty();
    }
}
