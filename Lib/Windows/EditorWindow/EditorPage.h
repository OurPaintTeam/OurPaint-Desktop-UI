#ifndef OURPAINT_DESKTOP_UI_PROJECTPAGE_H
#define OURPAINT_DESKTOP_UI_PROJECTPAGE_H

#include <QString>

#include "MenuTypes.h"
#include "DocumentTypes.h"
#include "../BaseEditorPage.h"

class QPushButton;
class QStackedWidget;

namespace UI {
    class ContainerWidget;
    class SideMenu;
    class TabBar;
    class TopBarEditor;
    class ToolBar;
    class CommandConsole;


    class EditorPage final : public BaseEditorPage {
        Q_OBJECT

    public:
        explicit EditorPage(QWidget* parent = nullptr);
        ~EditorPage() override = default;

        qint64 getActiveTabId() const;
        void setActiveTabId(qint64 id);
        TabBar* getTabBar() const;
        TopBarEditor* getTopBar() const;

    signals:
        // Dialog results originate here; UIManager connects directly to these.
        void createFileFromMenuTriggered();
        void openFileTriggered(const QString& path);
        void exportFileTriggered();
        void scriptTriggered(const QString& path);
        void returnToStartPageTriggered();



    protected:
        void changeEvent(QEvent *e) override;

    private:
        void initUI() override;
        void setupConnections();
        void onProjectAction(UI::projectMenuType p);

        void createTopBar();
        void createSideColumns();
        void createCenterColumn();
        void createWorkspace();
        void createSideContainers();
        void assembleLayout() const;

    private slots:
        void updatePageSlot();
        void openInformationPanel() const;
        void openMessengerPanel() const;
        void openFileSlot();
        void onOpenScriptSlot();

    public slots:
        void onAddTabSlot(const ProjectData& data);
        void onCloseTabSlot(qint64 id);
        void onDeleteTabSlot(const qint64 id);
        void onRenameTabSlot(ProjectData& data) const;

    private:
        void translate() const;
        
        QStackedWidget* centerStack_{nullptr};
        QWidget* workspacePage_{nullptr};

        TopBarEditor* topBar_{nullptr};
        TabBar* tabBar_{nullptr};
        SideMenu* leftColumn_{nullptr};
        SideMenu* rightColumn_{nullptr};

        ContainerWidget* messengerContainer_{nullptr};
        ContainerWidget* infoContainer_{nullptr};
        QPushButton* messengerButton_{nullptr};
        QPushButton* infoButton_{nullptr};

    };
} // namespace UI

#endif
