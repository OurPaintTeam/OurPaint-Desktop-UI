#ifndef OURPAINT_UI_UIMANAGER_H
#define OURPAINT_UI_UIMANAGER_H

#include <QAbstractItemModel>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVector>
#include <memory>

#include "../Actions/ActionTypes.h"
#include "../Documents/DocumentFileInfo.h"
#include "../Documents/DocumentInfo.h"
#include "../Documents/UnsavedChangesChoice.h"
#include "../Localization/LocalizationTypes.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"
#include "UIControlTypes.h"

class QWidget;
class QWindow;

namespace UI {
#ifndef OURPAINT_WASM
class LightEditorWindow;
#endif
class MainWindow;
class ModalPanel;

/// GUI-thread entry point. Construct after QApplication and destroy before it.
class UIManager final : public QObject {
    Q_OBJECT

public:
    UIManager();
    ~UIManager() override;

    void showStartPage();
    void showEditorPage();
    bool activateDocumentTab(DocumentID documentId);
    /// Replace the project snapshot. The host supplies unique, nonempty paths.
    void setStartPageDocuments(const QVector<DocumentFileInfo>& documents);
    void setRecentFiles(const QStringList& fullPaths);
    void renameStartPageDocument(const QString& path, const QString& newName);
    void showDocument(const DocumentInfo& document);
    void createDocumentTab(const DocumentInfo& document);
    void updateDocumentTabInfo(const DocumentInfo& document);
    void renameDocumentTab(DocumentID documentId, const QString& newName);
    /// Remove a tab after the host has resolved pending work or completed a detach.
    void closeDocumentTab(DocumentID documentId);
    /// The host owns the model. Pass nullptr to clear the binding for this document.
    void setConstructionTreeModel(DocumentID documentId, QAbstractItemModel* model);
    void setConstraintButtonsVisible(QVector<ConstraintType> constraints, bool visible);
    void setToolButtonsHighlighted(QVector<SketchAction> actions, bool highlighted);
    /// Set a window-wide command default and clear existing overrides for this action.
    void setActionEnabled(ActionId actionId, bool enabled);
    void setActionActive(ActionId actionId, bool active);
    void setSnapToolActive(SnapTool option, bool active);
    void setActionVisible(ActionId actionId, bool visible);
    void setMenuEnabled(ActionId menuAction, bool enabled);
    void setMenuVisible(ActionId menuAction, bool visible);
    void setEditorPanelVisible(EditorPanel panel, bool visible);
    void setDocumentTabCreationEnabled(bool enabled);
    void setDocumentTabCreationVisible(bool visible);
    void setSketchActionsEnabled(QVector<SketchAction> actions, bool enabled);
    void setSketchActionsVisible(QVector<SketchAction> actions, bool visible);
    void setSketchActionsActive(QVector<SketchAction> actions, bool active);
    void setToolNavigationButtonEnabled(ToolStackPage page, bool enabled);
    void setToolNavigationButtonVisible(ToolStackPage page, bool visible);
    void setToolNavigationPage(ToolStackPage page);
    void setSettings(const SettingsData& settings);
    /// Transfers ownership to the UI. The UI deletes the render when replaced, cleared, or
    /// when its window is destroyed. The caller must not delete it after this call.
    void setMainEditorWindowRender(QWindow* renderWindow);
    void clearMainEditorRender();
    void setMainEditorDofValue(quint64 value);
#ifndef OURPAINT_WASM
    void setLightEditorDofValue(DocumentID documentId, quint64 value);
#endif
    /// Request a path. Listen for savePathSelected before writing data.
    bool showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath = {}, const QString& validationError = {});
    bool showDownloadDialog(const DocumentInfo& document);
    bool showUnsavedChanges(const DocumentInfo& document);
#ifndef OURPAINT_WASM
    void approveLightEditorClose(DocumentID documentId);
#endif
    /// Complete a close request after resolving unsaved changes in the host.
    void approveApplicationClose();
    void showParameterInput(DocumentID documentId, ConstraintType constraint);
    void showNotification(const QString& message, NotificationSeverity severity);
    void hideNotification();
    bool isNotificationPresentationReady() const;
    /// Override a command for a known tab until it closes or the default is reset.
    void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
    void setUndoRedoEnabled(DocumentID documentId, bool canUndo, bool canRedo);
    /// Disabled by default because the host may own keyboard handling. Buttons remain available.
    void setUndoRedoShortcutsEnabled(bool enabled);
#ifndef OURPAINT_WASM
    /// Transfers ownership even on rejection. A rejected render is destroyed immediately.
    /// An accepted render lives until replacement or window destruction.
    void createAndShowLightEditorWindowWithRenderWindow(const DocumentInfo& document, QWindow* renderWindow);
    void closeLightEditorWindow(DocumentID documentId);
#endif
    bool setLanguage(UiLanguage language);

signals:
    /// Dispatch a typed command to the host. A request does not imply completion.
    void actionRequested(UI::ActionRequest request);
    /// Deliver the command without its prompt and identify the document at submission.
    void consoleCommandRequested(UI::DocumentID documentId, const QString& command);
    void recentFilesHovered();
    void documentDownloadConfirmed(UI::DocumentID documentId);
    void documentDownloadCancelled(UI::DocumentID documentId);
    /// Commit the selected path in the host only after a successful write.
    void savePathSelected(UI::DocumentID documentId, const QString& fullPath);
    void unsavedChangesChoice(UI::DocumentID documentId, UI::UnsavedChangesChoice choice);
    void parameterAccepted(UI::DocumentID documentId, UI::ConstraintType constraint, double value);
    void startPageShown();
    /// Report a nonzero document ID, or zero when no tab is active.
    void activeDocumentChanged(UI::DocumentID documentId);
    /// Ask the host to resolve any pending changes before approving shutdown.
    void applicationCloseRequested();
#ifndef OURPAINT_WASM
    void lightEditorCloseRequested(UI::DocumentID documentId);
#endif
    void editorWindowClosed();
    void notificationPresentationReady();
#ifndef OURPAINT_WASM
    void lightEditorClosed(UI::DocumentID documentId);
#endif

private:
#ifndef OURPAINT_WASM
    LightEditorWindow* ensureLightEditorWindow(const DocumentInfo& document);
    void routeLightEditorAction(DocumentID documentId, ActionRequest request);
#endif
#ifndef OURPAINT_WASM
    bool presentSavePathDialog(const DocumentInfo& document, const QString& suggestedPath, const QString& validationError, bool saveAs);
#endif
    QWidget* dialogOwner(DocumentID documentId) const;
    bool activateExistingModal();
    void submitConsoleCommand(DocumentID documentId, const QString& command);
    QPointer<ModalPanel> activeModal_;
    QHash<DocumentID, QPointer<QAbstractItemModel>> constructionTreeModels_;
    bool undoRedoShortcutsEnabled_{false};
    std::unique_ptr<MainWindow> mainWindow_;
#ifndef OURPAINT_WASM
    void applyLightEditorActions(LightEditorWindow& window, DocumentID documentId) const;
    using ActionValues = QHash<ActionId, bool>;
    ActionValues actionDefaults_;
    ActionValues actionVisibility_;
    ActionValues actionChecks_;
    QHash<DocumentID, ActionValues> lightEditorOverrides_;
    QHash<DocumentID, QPointer<LightEditorWindow>> lightEditorWindows_;
#endif
};
}  // namespace UI

#endif  // OURPAINT_UI_UIMANAGER_H
