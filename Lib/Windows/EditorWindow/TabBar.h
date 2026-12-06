#ifndef OURPAINT_DESKTOP_UI_TABBAR_H
#define OURPAINT_DESKTOP_UI_TABBAR_H

#include <QWidget>
#include <QPointer>

#include "MenuTypes.h"
#include "DocumentTypes.h"

class QHBoxLayout;
class QPushButton;
class QScrollArea;
class QDropEvent;
class QDragLeaveEvent;
class QPaintEvent;
class QFrame;

namespace UI {
    class TabMenu;
    class TabWidget;
    class TabDropOverlay;


    // Scrollable bar with draggable document tabs.
    class TabBar final : public QWidget {
        Q_OBJECT

    public:
        explicit TabBar(QWidget *parent = nullptr);
        void onTabMenuAction(UI::tabMenuType type);
        [[nodiscard]] bool isEmptyTab() const;

    signals:
        void renameTabTriggered(UI::ProjectData& data);
        void removeTabTriggered(const qint64 id);
        void createTabTriggered(const QString& name);
        void setActiveTabTriggered(const qint64 id);
        void openLightEditorWindowTriggered(const qint64 id);
        void closeTabTriggered(const qint64 id);
        void allTabsCloseTriggered();
        void tabMovedToAnotherWindow(qint64 fileId, quintptr sourceWindowPtr, quintptr targetWindowPtr);

    public slots:
        void renameTab(UI::ProjectData& data);
        qint64 getActiveTabId() const;
        void setActiveTabId(qint64 id);
        void deleteTabSlot(const qint64 id);
        UI::TabWidget* closeTabSlot(const qint64 id);
        void addTabSlot(const ProjectData& data);
        void createTabSlot();

    private slots:
        void setActiveTabSlot(UI::TabWidget *tab);
        void openTabMenuSlot(TabWidget *tab, const QPoint& localPos);

    protected:
        void dragEnterEvent(QDragEnterEvent *event) override;
        void dragMoveEvent(QDragMoveEvent *event) override;
        void dropEvent(QDropEvent *event) override;
        void dragLeaveEvent(QDragLeaveEvent *event) override;
        void paintEvent(QPaintEvent *event) override;
        void changeEvent(QEvent *e) override;
        bool eventFilter(QObject *obj, QEvent *event) override;

    private:
        void translate() const;
        void handleDrop(QDropEvent *event, const QPoint& position);
        void reorderTab(TabWidget *tab, int targetIndex);
        void beginTabDrag(TabWidget* tab);
        void updateDragPlaceholder(int x);
        void finishTabDrag(TabWidget* tab, Qt::DropAction action);
        int placeholderIndex() const;

        QWidget *tabBar_{nullptr};
        TabDropOverlay *dropOverlay_{nullptr};
        QHBoxLayout *tabLayout_{nullptr};
        QPushButton *plusButton_{nullptr};
        QHBoxLayout *mainLayout_{nullptr};
        QScrollArea *scrollArea_{nullptr};

        QVector<TabWidget*> tabs_{};
        TabWidget *activeTab_{nullptr};
        TabMenu *tabMenu_{nullptr};
        QPointer<TabWidget> contextTab_;
        QWidget* ownerWindow_{nullptr};
        int dropIndicatorX_{-1};
        bool showingDropIndicator_{false};
        QFrame* dragPlaceholder_{nullptr};
        QPointer<TabWidget> draggedTab_;
        int dragSourceIndex_{-1};

        void createPlusButton();

        bool removeTab(TabWidget *tab);
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_TABBAR_H
