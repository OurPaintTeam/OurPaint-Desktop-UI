#ifndef OURPAINT_UI_EDITORPAGE_H
#define OURPAINT_UI_EDITORPAGE_H

#include "BaseEditorPage.h"
#include "../Actions/ActionSystem.h"
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"

#include <QVector>

class QPropertyAnimation;

namespace UI {
    class TabPanelWidget;
    class SettingsPanel;
    class EditorTopBar;
    class ToolsWidget;
    class ToolNavigationWidget;
    class BaseFramelessPanel;
    class ConsolePanel;

    class EditorPage final : public BaseEditorPage {
        Q_OBJECT

    public:
        explicit EditorPage(ActionSystem& actions, QWidget *parent = nullptr);
        DocumentID activeDocumentId() const;
        void openDocument(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
        void setSettings(const SettingsData& settings);
        void setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<SketchAction>& actions, bool highlighted);
        bool handleLocalAction(const ActionRequest& request);

    signals:
        void documentTabsEmpty();
        void activeDocumentChanged(UI::DocumentID documentId);

    protected:
        void showEvent(QShowEvent *event) override;
        void hideEvent(QHideEvent *event) override;

    private:
        TabPanelWidget *documentTabs_{nullptr};
        SettingsPanel *settingsPanel_{nullptr};
        EditorTopBar *editorTopBar_{nullptr};
        ToolsWidget *toolsWidget_{nullptr};
        ToolNavigationWidget *toolNavigation_{nullptr};
        BaseFramelessPanel *constructionTreePanel_{nullptr};
        ConsolePanel *consolePanel_{nullptr};
        BaseFramelessPanel *aboutApplicationPanel_{nullptr};
        ActionSystem *actionSystem_{nullptr};
        QPropertyAnimation *documentTabsAnimation_{nullptr};
        bool documentTabsExpanded_{true};

        void toggleDocumentTabs();
        void togglePanel(BaseFramelessPanel *panel, int rightOffset, int topOffset);
    };
}

#endif // OURPAINT_UI_EDITORPAGE_H
