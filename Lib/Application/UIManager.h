#ifndef OURPAINT_UI_UIMANAGER_H
#define OURPAINT_UI_UIMANAGER_H

#include "../Localization/LocalizationTypes.h"
#include "../Actions/ActionTypes.h"
#include "../Documents/DocumentInfo.h"
#include "../Documents/UnsavedChangesChoice.h"
#include "../Settings/SettingsData.h"
#include "../Widgets/NotificationSeverity.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QVector>

#include <memory>

#ifndef OURPAINT_WASM
class QOpenGLWidget;
#endif
class QWindow;

namespace UI {
    class LightEditorWindow;
    class MainWindow;
    class ModalPanel;

    class UIManager final : public QObject {
        Q_OBJECT

    public:
        UIManager();
        ~UIManager() override;

        void showStartPage();
        void showEditorPage();
        void setStartPageDocuments(const QVector<DocumentInfo>& documents);
        void renameStartPageDocument(DocumentID documentId, const QString& newName);
        void showDocument(const DocumentInfo& document);
        void createDocumentTab(const DocumentInfo& document);
        void updateDocumentTabInfo(const DocumentInfo& document);
        void renameDocumentTab(DocumentID documentId, const QString& newName);
        void closeDocumentTab(DocumentID documentId);
        void setConstraintButtonsVisible(QVector<ConstraintType> constraints, bool visible);
        void setToolButtonsHighlighted(QVector<SketchAction> actions, bool highlighted);
        void setSettings(const SettingsData& settings);
#ifndef OURPAINT_WASM
        // Transfers ownership to the UI. The UI deletes the render when replaced, cleared, or
        // when its window is destroyed; the caller must not delete it after this call.
        void setMainEditorRender(QOpenGLWidget *renderWidget);
#endif
        void setMainEditorWindowRender(QWindow *renderWindow);
        void clearMainEditorRender();
        void setMainEditorDofValue(quint64 value);
        void setLightEditorDofValue(DocumentID documentId, quint64 value);
        bool showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath = {},
                                const QString& validationError = {});
        bool showUnsavedChanges(const DocumentInfo& document);
        void approveLightEditorClose(DocumentID documentId);
        void approveApplicationClose();
        void showParameterInput(DocumentID documentId, ConstraintType constraint);
        void showNotification(const QString& message, NotificationSeverity severity);
        void hideNotification();
        void setDocumentActionEnabled(DocumentID documentId, ActionId actionId, bool enabled);
        void setUndoRedoEnabled(DocumentID documentId, bool canUndo, bool canRedo);
#ifndef OURPAINT_WASM
        // Transfers ownership to the UI. The UI deletes the render when replaced or when its
        // window is destroyed; the caller must not delete it after this call.
        void createAndShowLightEditorWindow(const DocumentInfo& document, QOpenGLWidget *renderWidget);
#endif
        void createAndShowLightEditorWindowWithRenderWindow(const DocumentInfo& document,
                                                           QWindow *renderWindow);
        void closeLightEditorWindow(DocumentID documentId);
        bool setLanguage(UiLanguage language);

    signals:
        void actionRequested(UI::ActionRequest request);
        void savePathSelected(UI::DocumentID documentId, const QString& fullPath);
        void savePathCanceled(UI::DocumentID documentId);
        void unsavedChangesChoice(UI::DocumentID documentId, UI::UnsavedChangesChoice choice);
        void parameterAccepted(UI::DocumentID documentId, UI::ConstraintType constraint, double value);
        void startPageShown();
        void activeDocumentChanged(UI::DocumentID documentId);
        void applicationCloseRequested();
        void lightEditorCloseRequested(UI::DocumentID documentId);
        void editorWindowClosed();
        void lightEditorClosed(UI::DocumentID documentId);

    private:
        LightEditorWindow *ensureLightEditorWindow(const DocumentInfo& document);
        bool activateExistingModal();
        QPointer<ModalPanel> activeModal_;
        std::unique_ptr<MainWindow> mainWindow_;
        QHash<DocumentID, QPointer<LightEditorWindow>> lightEditorWindows_;
    };
}

#endif // OURPAINT_UI_UIMANAGER_H
