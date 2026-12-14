#ifndef OURPAINT_APP_UICONTROLLER_H
#define OURPAINT_APP_UICONTROLLER_H

#include "SettingsStore.h"
#include "DocumentHistory.h"

#include <Core/Scene/Scene.h>
#include <Render/ViewportWidget.h>
#include <Application/UIManager.h>
#include <Widgets/NotificationManager.h>

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QQueue>
#include <QSet>
#include <QVector>

#include <memory>

namespace AppUI {
    class UIController final : public QObject {
        Q_OBJECT

    public:
        UIController();
        void start();
        void setDofValue(quint64 value);
        void setDofValue(UI::DocumentID documentId, quint64 value);
        void setConstraintButtonsVisible(const QVector<UI::ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<UI::SketchAction>& actions, bool highlighted);
        bool reportDocumentSaveResult(UI::DocumentID documentId, const QString& fullPath,
                                      bool succeeded);
        void notifyUser(const QString& message);
        void notifyUser(UI::TextId textId, const QString& value);
        bool pushDocumentCommand(UI::DocumentID documentId,
                                 std::unique_ptr<QUndoCommand> command);

    signals:
        void scriptFileOpenRequested(const QString& path);
        void documentSaveRequested(UI::DocumentID documentId, const QString& fullPath);
        void saveAllDocumentsRequested();
        void documentExportRequested(UI::DocumentID documentId, const QString& extension);
        void activeDocumentChanged(UI::DocumentID documentId);
        void activeToolChanged(UI::SketchAction action);
        void constraintParameterEntered(UI::DocumentID documentId, UI::ConstraintType constraint,
                                        double value);

    private:
        enum class CloseIntent {
            None,
            MainDocument,
            LightEditor,
            Application
        };

        struct PendingSave final {
            QString path;
            CloseIntent closeIntent{CloseIntent::None};
            quint64 documentRevision{0};
        };

        QVector<UI::DocumentInfo>::iterator findDocument(UI::DocumentID documentId);
        bool isOpen(UI::DocumentID documentId) const;
        void openDocument(UI::DocumentID documentId);
        void openDocumentFile(const QString& path);
        void openScriptFile(const QString& path);
        void renameDocument(UI::DocumentID documentId, const QString& requestedName);
        void createDocument(const QString& requestedName);
        void createNewDocument();
        bool addDocument(const QString& name, const QString& path);
        QString uniqueDocumentName(const QString& preferredName) const;
        void requestDocumentSave(UI::DocumentID documentId,
                                 CloseIntent closeIntent = CloseIntent::None);
        void handleSavePathSelected(UI::DocumentID documentId, const QString& fullPath);
        void handleSavePathCanceled(UI::DocumentID documentId);
        void handleUnsavedChangesChoice(UI::DocumentID documentId,
                                        UI::UnsavedChangesChoice choice);
        void handleApplicationCloseRequested();
        void handleLightEditorCloseRequested(UI::DocumentID documentId);
        void requestCloseConfirmation(UI::DocumentID documentId, CloseIntent closeIntent);
        void beginDocumentSave(UI::DocumentID documentId, const QString& path,
                               CloseIntent closeIntent);
        void finishCloseIntent(UI::DocumentID documentId, CloseIntent closeIntent);
        void cancelCloseIntent(CloseIntent closeIntent);
        void processApplicationClose();
        void cancelApplicationClose();
        QString initialSavePath(const UI::DocumentInfo& document) const;
        void requestDocumentExport(UI::DocumentID documentId, UI::ActionId exportAction);
        void closeDocument(UI::DocumentID documentId);
        void closeDocumentNow(UI::DocumentID documentId);
        void deleteDocument(UI::DocumentID documentId);
        void detachDocument(UI::DocumentID documentId);
        void returnDocumentToMain(UI::DocumentID documentId);
        void handleMainActiveDocumentChanged(UI::DocumentID documentId);
        void handleActionRequest(const UI::ActionRequest& request);
        void publishUndoRedoState(UI::DocumentID documentId);
        void handleMainEditorClosed();
        void handleLightEditorClosed(UI::DocumentID documentId);
        void handleToolActivatedForDocument(UI::DocumentID documentId, UI::SketchAction action);
        void ensureMainRenderer();
        void connectRenderer(::Render::ViewportWidget *renderer, UI::DocumentID fixedDocumentId);
        std::shared_ptr<Core::Scene> sceneFor(UI::DocumentID documentId) const;
        void applyInteractionTool(::Render::ViewportWidget& renderer,
                                  const UI::SketchAction& action) const;
        void releaseMainRendererIfUnused();
        void handleSettingChanged(const UI::SettingsChangePayload& change);
        void applyRenderSettings(::Render::ViewportWidget& renderer) const;
        QString normalizedName(const QString& name) const;
        bool isNameAvailable(const QString& name, UI::DocumentID excludedDocumentId = 0) const;

        QVector<UI::DocumentInfo> documents_;
        QHash<UI::DocumentID, std::shared_ptr<Core::Scene>> scenes_;
        QHash<UI::DocumentID, UI::SketchAction> documentTools_;
        QSet<UI::DocumentID> mainRenderDocumentIds_;
        QHash<UI::DocumentID, quint64> documentDof_;
        QHash<UI::DocumentID, QPointer<::Render::ViewportWidget>> lightRenderers_;
        QPointer<::Render::ViewportWidget> mainRenderer_;
        SettingsStore settingsStore_;
        UI::SettingsData settings_;
        UI::DocumentID activeMainDocumentId_{0};
        UI::DocumentID nextDocumentId_{1};
        bool started_{false};
        DocumentHistory documentHistory_;
        UI::UIManager uiManager_;
        UI::NotificationManager notificationManager_;
        QHash<UI::DocumentID, CloseIntent> pendingCloseIntents_;
        QHash<UI::DocumentID, PendingSave> pendingSaves_;
        QQueue<UI::DocumentID> applicationCloseQueue_;
        bool applicationClosePending_{false};
    };
}

#endif // OURPAINT_APP_UICONTROLLER_H
