#ifndef OURPAINT_UI_TABPANELWIDGET_H
#define OURPAINT_UI_TABPANELWIDGET_H

#include "../ThemePanelWidget.h"
#include "../../Documents/DocumentInfo.h"

#include <QHash>
#include <QPointer>
#include <QRect>
#include <QVector>

class QButtonGroup;
class QHBoxLayout;
class QParallelAnimationGroup;
#ifndef OURPAINT_WASM
class QPropertyAnimation;
#endif
class QScrollArea;

namespace UI {
    class DocumentTabWidget;
#ifndef OURPAINT_WASM
    class DocumentConfirmationPanel;
#endif
    class ToolButton;

    class TabPanelWidget final : public ThemePanelWidget {
        Q_OBJECT
        Q_PROPERTY(int collapseHeight READ collapseHeight WRITE setCollapseHeight)

    public:
        explicit TabPanelWidget(QWidget *parent = nullptr);
        int collapseHeight() const;
        void setCollapseHeight(int height);
        void restoreExpandedHeightConstraints();
        void setDocumentTabCreationEnabled(bool enabled);
        void setDocumentTabCreationVisible(bool visible);

        DocumentTabWidget *addDocumentTab(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
#ifndef OURPAINT_WASM
        void detachDocumentTab(DocumentID documentId);
#endif
        void setActiveTab(DocumentTabWidget *tab);
        bool activateDocumentTab(DocumentID documentId);
        DocumentTabWidget *activeTab() const;

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;

    signals:
        void activeTabChanged(UI::DocumentTabWidget *tab);
        void documentRenameRequested(UI::DocumentID documentId, const QString& newName);
        void documentCreationRequested(const QString& name);
        void documentCloseRequested(UI::DocumentID documentId);
#ifndef OURPAINT_WASM
        void documentDeleteRequested(UI::DocumentID documentId);
        void documentTabDetached(UI::DocumentID documentId);
#endif
#ifndef OURPAINT_WASM
        void documentTabsEmpty();
#endif

    private:
        DocumentTabWidget *createTabWidget(const DocumentInfo& document);
        void beginNewDocumentTab();
#ifndef OURPAINT_WASM
        void showDeleteConfirmation(const DocumentInfo& document);
#endif
        void showTabContextMenu(DocumentTabWidget *tab, const QPoint& globalPosition);
        void reorderTab(DocumentTabWidget *tab, int globalX);
#ifndef OURPAINT_WASM
        void handleTabDragMoved(DocumentTabWidget *tab, const QPoint& globalPosition, bool detached);
        void handleTabDragFinished(DocumentTabWidget *tab, const QPoint& globalPosition, bool detached);
        void startDetachedTabDrag(DocumentTabWidget *tab, const QPoint& globalPosition);
        void updateDetachedTabDrag(const QPoint& globalPosition);
#endif
        void rebuildTabStripLayout();
#ifndef OURPAINT_WASM
        void moveDetachedPlaceholder(int targetIndex);
        void removeDetachedPlaceholder();
        void dockDraggedTab();
        void detachDraggedTab();
        void moveFloatingPreview(const QPoint& globalPosition);
        bool isDockPosition(const QPoint& globalPosition) const;
#endif
        void stopReorderAnimation();
#ifndef OURPAINT_WASM
        void stopFloatingPositionAnimation();
#endif
        void updateAddTabSpacing();
        QHash<QWidget *, QRect> captureTabStripGeometries() const;
        void animateTabStripShift(const QHash<QWidget *, QRect>& startingGeometries,
                                  const QVector<QWidget *>& animatedWidgets,
                                  QWidget *excludedWidget = nullptr);
        void removeTabWidget(DocumentTabWidget *tab);

        void revealActiveTab();

        bool revealPending_{false};
        QScrollArea *tabViewport_{nullptr};
        QHBoxLayout *tabsLayout_{nullptr};
        QParallelAnimationGroup *reorderAnimation_{nullptr};
#ifndef OURPAINT_WASM
        QPropertyAnimation *floatingPositionAnimation_{nullptr};
#endif
        QWidget *addTabSpacing_{nullptr};
        ToolButton *addTabButton_{nullptr};
        QButtonGroup *buttonGroup_{nullptr};
        QVector<DocumentTabWidget *> tabs_;
        DocumentTabWidget *activeTab_{nullptr};
        DocumentTabWidget *pendingNewTab_{nullptr};
#ifndef OURPAINT_WASM
        DocumentTabWidget *draggedTab_{nullptr};
        DocumentTabWidget *floatingPreview_{nullptr};
        QWidget *tabPlaceholder_{nullptr};
        QPointer<DocumentConfirmationPanel> deleteConfirmationPanel_;
#endif
    };
}

#endif // OURPAINT_UI_TABPANELWIDGET_H
