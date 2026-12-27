#ifndef OURPAINT_UI_MAINWINDOW_H
#define OURPAINT_UI_MAINWINDOW_H

#include <QPointer>
#include <QStringList>
#include <QVector>
#include <functional>

#include "../Actions/ActionTypes.h"
#include "../Application/UIControlTypes.h"
#include "../Documents/DocumentFileInfo.h"
#include "../Documents/DocumentInfo.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"
#include "BaseWindow.h"
#include "FirstFrameWaiter.h"

#ifdef OURPAINT_WASM
#include <QByteArray>
#include <QTemporaryDir>
#endif

class QAbstractItemModel;
class QCloseEvent;
class QMoveEvent;
class QResizeEvent;
class QWindow;

namespace UI {
class ActionSystem;
class EditorPage;
class StartPage;
class NotificationToast;
class UIManager;

class MainWindow final : public BaseWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

    void dispatchAction(ActionRequest request);
    void finishConsoleSubmission(const QString& error = {});
    void showStartPage();
    void showEditorPage();
    bool activateDocumentTab(DocumentID documentId);
    void setStartPageDocuments(const QVector<DocumentFileInfo>& documents);
    void setRecentFiles(const QStringList& fullPaths);
    void renameStartPageDocument(const QString& path, const QString& newName);
    void showDocument(const DocumentInfo& document);
    void createDocumentTab(const DocumentInfo& document);
    void updateDocumentTabInfo(const DocumentInfo& document);
    void renameDocumentTab(DocumentID documentId, const QString& newName);
    void closeDocumentTab(DocumentID documentId);
    void setConstructionTreeModel(DocumentID documentId, QAbstractItemModel* model);
    void setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, bool visible);
    void setToolButtonsHighlighted(const QVector<SketchAction>& actions, bool highlighted);
    void setActionEnabled(ActionId actionId, bool enabled);
    void setActionActive(ActionId actionId, bool active);
    void setSnapToolActive(SnapTool option, bool active);
    void setActionVisible(ActionId actionId, bool visible);
    void setMenuEnabled(ActionId menuAction, bool enabled);
    void setMenuVisible(ActionId menuAction, bool visible);
    void setEditorPanelVisible(EditorPanel panel, bool visible);
    void setDocumentTabCreationEnabled(bool enabled);
    void setDocumentTabCreationVisible(bool visible);
    void setSketchActionsEnabled(const QVector<SketchAction>& actions, bool enabled);
    void setSketchActionsVisible(const QVector<SketchAction>& actions, bool visible);
    void setSketchActionsActive(const QVector<SketchAction>& actions, bool active);
    void setToolNavigationButtonEnabled(ToolStackPage page, bool enabled);
    void setToolNavigationButtonVisible(ToolStackPage page, bool visible);
    void setToolNavigationPage(ToolStackPage page);
    void setSettings(const SettingsData& settings);
    void setMainEditorWindowRender(QWindow* renderWindow);
    void clearMainEditorRender();
    void setDofValue(quint64 value);
    void showNotification(const QString& message, NotificationSeverity severity);
    void hideNotification();
    bool isNotificationPresentationReady() const;
    bool canHostDialog() const;
    void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
    void approveClose();

protected:
    void closeEvent(QCloseEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

signals:
    void consoleCommandEntered(UI::DocumentID documentId, const QString& command);
    void actionRequested(UI::ActionRequest request);
    void recentFilesHovered();
    void startPageShown();
    void activeDocumentChanged(UI::DocumentID documentId);
    void closeRequested();
    void editorWindowClosed();
    void notificationPresentationReady();

private:
    friend class UIManager;

    enum class Phase { StartPage, EnteringEditor, WaitingForFrame, RevealingEditor, Editor, Closing, CloseApproved, Closed };

    void positionNotification();
    void routeAction(const ActionRequest& request);
#ifdef OURPAINT_WASM
    QString createTemporaryFileCopy(const QString& fileName, const QByteArray& contents);
#endif
    void presentEditorPage();
    bool isPresentingEditor() const;
    void editorPageEntered();
    void revealEditorPage();
    void finishEditorReveal();
    bool isClosing() const;

    std::function<bool(const ActionRequest&, DocumentID)> offerHostAction_;
    ActionSystem* actions_{nullptr};
    QString projectsDirectory_;
    QString scriptsDirectory_;
#ifdef OURPAINT_WASM
    QTemporaryDir importedFilesDirectory_;
#endif

    StartPage* startPage_{nullptr};
    EditorPage* editorPage_{nullptr};
    QPointer<NotificationToast> notificationToast_;
    QPointer<QWindow> mainEditorRender_;
    FirstFrameWaiter firstFrameWaiter_{this};
    Phase phase_{Phase::StartPage};
    bool hasShownEditor_{false};
};
}  // namespace UI

#endif  // OURPAINT_UI_MAINWINDOW_H
