#ifndef OURPAINT_UI_UIMANAGER_H
#define OURPAINT_UI_UIMANAGER_H

#include "../Localization/LocalizationTypes.h"
#include "../Actions/ActionTypes.h"
#include "UIControlTypes.h"
#include "../Documents/DocumentFileInfo.h"
#include "../Documents/DocumentInfo.h"
#include "../Documents/UnsavedChangesChoice.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"

#ifndef OURPAINT_WASM
#include <QHash>
#endif
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QVector>

#include <memory>

class QWindow;

namespace UI {
#ifndef OURPAINT_WASM
    class LightEditorWindow;
#endif
    class MainWindow;
    class ModalPanel;

    class UIManager final : public QObject {
        Q_OBJECT

    public:
        UIManager();
        ~UIManager() override;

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
        void setConstraintButtonsVisible(QVector<ConstraintType> constraints, bool visible);
        void setToolButtonsHighlighted(QVector<SketchAction> actions, bool highlighted);
        void setActionEnabled(ActionId actionId, bool enabled);
        void setActionActive(ActionId actionId, bool active);
        void setConstraintOptionActive(ConstraintOption option, bool active);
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
        // Transfers ownership to the UI. The UI deletes the render when replaced, cleared, or
        // when its window is destroyed; the caller must not delete it after this call.
        void setMainEditorWindowRender(QWindow *renderWindow);
        void clearMainEditorRender();
        void setMainEditorDofValue(quint64 value);
#ifndef OURPAINT_WASM
        void setLightEditorDofValue(DocumentID documentId, quint64 value);
#endif
        bool showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath = {},
                                const QString& validationError = {});
        bool showDownloadDialog(const DocumentInfo& document);
        bool showUnsavedChanges(const DocumentInfo& document);
#ifndef OURPAINT_WASM
        void approveLightEditorClose(DocumentID documentId);
#endif
        void approveApplicationClose();
        void showParameterInput(DocumentID documentId, ConstraintType constraint);
        void showNotification(const QString& message, NotificationSeverity severity);
        void hideNotification();
        bool isNotificationPresentationReady() const;
        void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
        void setUndoRedoEnabled(DocumentID documentId, bool canUndo, bool canRedo);
#ifndef OURPAINT_WASM
        // Transfers ownership to the UI. The UI deletes the render when replaced or when its
        // window is destroyed; the caller must not delete it after this call.
        void createAndShowLightEditorWindowWithRenderWindow(const DocumentInfo& document,
                                                           QWindow *renderWindow);
        void closeLightEditorWindow(DocumentID documentId);
#endif
        bool setLanguage(UiLanguage language);

    signals:
        void actionRequested(UI::ActionRequest request);
        void recentFilesHovered();
        void documentDownloadConfirmed(UI::DocumentID documentId);
        void savePathSelected(UI::DocumentID documentId, const QString& fullPath);
        void unsavedChangesChoice(UI::DocumentID documentId, UI::UnsavedChangesChoice choice);
        void parameterAccepted(UI::DocumentID documentId, UI::ConstraintType constraint, double value);
        void startPageShown();
        void activeDocumentChanged(UI::DocumentID documentId);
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
        LightEditorWindow *ensureLightEditorWindow(const DocumentInfo& document);
#endif
        bool activateExistingModal();
        QPointer<ModalPanel> activeModal_;
        std::unique_ptr<MainWindow> mainWindow_;
#ifndef OURPAINT_WASM
        QHash<DocumentID, QPointer<LightEditorWindow>> lightEditorWindows_;
#endif
    };
}

#endif // OURPAINT_UI_UIMANAGER_H
