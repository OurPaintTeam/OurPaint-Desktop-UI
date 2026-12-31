#pragma once

#include <QObject>
#include <QPoint>
#include <optional>

class QPropertyAnimation;
class QWidget;
namespace UI {
class TabPanelWidget;
class DocumentTabWidget;

class TabDragSession final : public QObject {
public:
    explicit TabDragSession(TabPanelWidget &panel) : panel_(panel) {}
    void removing(DocumentTabWidget *tab);
    void handleTabDragMoved(DocumentTabWidget *tab, const QPoint &globalPosition, bool detached);
    void handleTabDragFinished(DocumentTabWidget *tab, const QPoint &globalPosition, bool detached);
#ifndef OURPAINT_WASM
    bool active() const { return draggedTab_ || reordering_; }
    DocumentTabWidget *detachedTab() const { return draggedTab_; }
    QWidget *placeholder() const { return tabPlaceholder_; }
#endif
private:
    TabPanelWidget &panel_;
    int targetIndex(const DocumentTabWidget *tab, int globalX) const;
    void reorderTab(DocumentTabWidget *tab, int globalX);
#ifndef OURPAINT_WASM
    bool eventFilter(QObject *watched, QEvent *event) override;
    void endReorder();
    DocumentTabWidget *reordering_{};
    void restoreSource();
    void startDetachedTabDrag(DocumentTabWidget *tab, const QPoint &globalPosition);
    void updateDetachedTabDrag(const QPoint &globalPosition);
    void moveDetachedPlaceholder(int targetIndex);
    void removeDetachedPlaceholder();
    void clearFloatingPreview();
    void dockDraggedTab();
    void detachDraggedTab();
    void moveFloatingPreview(const QPoint &globalPosition);
    void stopFloatingPositionAnimation();
    bool isDockPosition(const QPoint &globalPosition) const;
    QPropertyAnimation *floatingPositionAnimation_{nullptr};
    DocumentTabWidget *draggedTab_{nullptr};
    std::optional<qsizetype> dragStartIndex_;
    DocumentTabWidget *floatingPreview_{nullptr};
    QWidget *tabPlaceholder_{nullptr};
#endif
};
}  // namespace UI
