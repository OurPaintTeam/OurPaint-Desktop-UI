#ifndef OURPAINT_UI_UIMANAGER_H
#define OURPAINT_UI_UIMANAGER_H

#include "../Localization/LocalizationTypes.h"
#include "../Actions/ActionTypes.h"
#include "UIControlTypes.h"
#ifndef OURPAINT_WASM
#include "../Documents/DocumentFileInfo.h"
#endif
#include "../Documents/DocumentInfo.h"
#ifndef OURPAINT_WASM
#include "../Documents/UnsavedChangesChoice.h"
#endif
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"

#ifndef OURPAINT_WASM
#include <QHash>
#endif
#include <QObject>
#include <QPointer>
#ifdef OURPAINT_WASM
#include <QByteArray>
#endif
#include <QVector>

#include <memory>

class QWindow;
class QWidget;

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

#ifdef OURPAINT_WASM
        void showEditor();
#else
        void showStartPage();
        void showEditorPage();
#endif
        bool activateDocumentTab(DocumentID documentId);
#ifndef OURPAINT_WASM
        void setStartPageDocuments(const QVector<DocumentFileInfo>& documents);
        void renameStartPageDocument(const QString& path, const QString& newName);
#endif
        void showDocument(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
        void setConstraintButtonsVisible(QVector<ConstraintType> constraints, bool visible);
        void setToolButtonsHighlighted(QVector<SketchAction> actions, bool highlighted);
        void setActionEnabled(ActionId actionId, bool enabled);
        void setActionActive(ActionId actionId, bool active);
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
        bool showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath = {},
                                const QString& validationError = {});
        bool showUnsavedChanges(const DocumentInfo& document);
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
#ifdef OURPAINT_WASM
        void documentFileOpenRequested(const QString& name, const QByteArray& contents);
        void scriptFileOpenRequested(const QString& name, const QByteArray& contents);
#endif
#ifndef OURPAINT_WASM
        void savePathSelected(UI::DocumentID documentId, const QString& fullPath);
        void unsavedChangesChoice(UI::DocumentID documentId, UI::UnsavedChangesChoice choice);
#endif
        void parameterAccepted(UI::DocumentID documentId, UI::ConstraintType constraint, double value);
#ifndef OURPAINT_WASM
        void startPageShown();
#endif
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
#ifdef OURPAINT_WASM
        bool confirmDownload(const ActionRequest& request);
#endif
        QPointer<ModalPanel> activeModal_;
        std::unique_ptr<MainWindow> mainWindow_;
#ifndef OURPAINT_WASM
        QHash<DocumentID, QPointer<LightEditorWindow>> lightEditorWindows_;
#endif
    };
}

#endif // OURPAINT_UI_UIMANAGER_H
