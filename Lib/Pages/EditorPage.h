#ifndef OURPAINT_UI_EDITORPAGE_H
#define OURPAINT_UI_EDITORPAGE_H

#include <QStringList>
#include <QVector>
#include <optional>

#include "../Actions/ActionSystem.h"
#include "../Application/UIControlTypes.h"
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"
#include "BaseEditorPage.h"

class QAbstractItemModel;
class QPropertyAnimation;

namespace UI {
class TabPanelWidget;
class SettingsPanel;
class EditorTopBar;
class ToolsWidget;
class ToolNavigationWidget;
class BaseFramelessPanel;
class ConsolePanel;
class ConstructionTreePanel;

class EditorPage final : public BaseEditorPage {
    Q_OBJECT

public:
    explicit EditorPage(ActionSystem &actions, QWidget *parent = nullptr);
    DocumentInfo activeDocument() const;
    DocumentID activeDocumentId() const;
    void finishConsoleSubmission(const QString &error);
    bool activateDocumentTab(DocumentID documentId);
    void openDocument(const DocumentInfo &document);
    void createDocumentTab(const DocumentInfo &document);
    void updateDocumentTabInfo(const DocumentInfo &document);
    void renameDocumentTab(DocumentID documentId, const QString &newName);
    void closeDocumentTab(DocumentID documentId);
    void setConstructionTreeModel(QAbstractItemModel *model);
    void setSettings(const SettingsData &settings);
    void setSnapToolActive(SnapTool option, bool active);
    void setConstraintButtonsVisible(const QVector<ConstraintType> &constraints, bool visible);
    void setToolButtonsHighlighted(const QVector<SketchAction> &actions, bool highlighted);
    void setActionVisible(ActionId actionId, bool visible);
    void setMenuEnabled(ActionId menuAction, bool enabled);
    void setMenuVisible(ActionId menuAction, bool visible);
    void setEditorPanelVisible(EditorPanel panel, bool visible);
    void setDocumentTabCreationEnabled(bool enabled);
    void setDocumentTabCreationVisible(bool visible);
    void setSketchActionsEnabled(const QVector<SketchAction> &actions, bool enabled);
    void setSketchActionsVisible(const QVector<SketchAction> &actions, bool visible);
    void setSketchActionsActive(const QVector<SketchAction> &actions, bool active);
    void setToolNavigationButtonEnabled(ToolStackPage page, bool enabled);
    void setToolNavigationButtonVisible(ToolStackPage page, bool visible);
    void setToolNavigationPage(ToolStackPage page);
    bool handleLocalAction(const ActionRequest &request);
    void setRecentFiles(const QStringList &fullPaths);

signals:
    void consoleCommandEntered(UI::DocumentID documentId, const QString &command);
    void documentTabsEmpty();
    void activeDocumentChanged(UI::DocumentID documentId);
    void recentFilesHovered();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    TabPanelWidget *documentTabs_{nullptr};
    SettingsPanel *settingsPanel_{nullptr};
    EditorTopBar *editorTopBar_{nullptr};
    ToolsWidget *toolsWidget_{nullptr};
    ToolNavigationWidget *toolNavigation_{nullptr};
    ConstructionTreePanel *constructionTreePanel_{nullptr};
    ConsolePanel *consolePanel_{nullptr};
    BaseFramelessPanel *aboutApplicationPanel_{nullptr};
    ActionSystem *actionSystem_{nullptr};
    QPropertyAnimation *documentTabsAnimation_{nullptr};
    bool documentTabsExpanded_{true};
    bool snapEnabled_{false};

    void updatePanel(EditorPanel panel, std::optional<bool> visible);
    void setDocumentTabsVisible(bool visible);
    void setPanelVisible(BaseFramelessPanel *panel, std::optional<bool> visible, int rightOffset, int topOffset);
    void updateShortcutContext();
    void disableToolShortcuts();
};
}  // namespace UI

#endif  // OURPAINT_UI_EDITORPAGE_H
