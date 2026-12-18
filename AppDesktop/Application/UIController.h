#ifndef OURPAINT_APP_UICONTROLLER_H
#define OURPAINT_APP_UICONTROLLER_H

#include <Settings/SettingsStore.h>

#include <Render/ViewportWindow.h>
#include <Application/UIManager.h>
#include <Widgets/NotificationManager.h>

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QQueue>
#include <QSet>
#include <QVector>
#include <QStringList>


namespace AppUI {
    class UIController final : public QObject {
        Q_OBJECT

    public:
        UIController();
        void start();
        bool activateDocumentTab(UI::DocumentID documentId);
        void setDofValue(quint64 value);
        void setDofValue(UI::DocumentID documentId, quint64 value);
        void setConstraintButtonsVisible(const QVector<UI::ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<UI::SketchAction>& actions, bool highlighted);
        void setActionEnabled(UI::ActionId actionId, bool enabled);
        void setActionActive(UI::ActionId actionId, bool active);
        void setActionVisible(UI::ActionId actionId, bool visible);
        void setMenuEnabled(UI::ActionId menuAction, bool enabled);
        void setMenuVisible(UI::ActionId menuAction, bool visible);
        void setEditorPanelVisible(UI::EditorPanel panel, bool visible);
        void setDocumentTabCreationEnabled(bool enabled);
        void setDocumentTabCreationVisible(bool visible);
        void setSketchActionsEnabled(const QVector<UI::SketchAction>& actions, bool enabled);
        void setSketchActionsVisible(const QVector<UI::SketchAction>& actions, bool visible);
        void setSketchActionsActive(const QVector<UI::SketchAction>& actions, bool active);
        void setToolNavigationButtonEnabled(UI::ToolStackPage page, bool enabled);
        void setToolNavigationButtonVisible(UI::ToolStackPage page, bool visible);
        void setToolNavigationPage(UI::ToolStackPage page);
        void closeDocumentTab(UI::DocumentID documentId);
        bool reportDocumentSaveResult(UI::DocumentID documentId, const QString& fullPath,
                                      bool succeeded);
        void notifyUser(const QString& message,
                        UI::NotificationSeverity severity = UI::NotificationSeverity::Info);
        void notifyUser(UI::TextId textId, const QString& value,
                        UI::NotificationSeverity severity = UI::NotificationSeverity::Info);
        bool markDocumentModified(UI::DocumentID documentId);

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

        struct DocumentRevision final {
            quint64 current{0};
            quint64 saved{0};
        };

        struct PendingSave final {
            QString path;
            CloseIntent closeIntent{CloseIntent::None};
            quint64 documentRevision{0};
        };

        QVector<UI::DocumentInfo>::iterator findDocument(UI::DocumentID documentId);
        QVector<UI::DocumentInfo>::iterator findDocument(const QString& path);
        QVector<UI::DocumentFileInfo> startPageDocumentInfos() const;
        void addRecentFile(const QString& path);
        bool isDocumentModified(UI::DocumentID documentId) const;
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
        void publishDocumentActionState(UI::DocumentID documentId);
        void handleMainEditorClosed();
        void handleLightEditorClosed(UI::DocumentID documentId);
        void handleToolActivatedForDocument(UI::DocumentID documentId, UI::SketchAction action);
        void ensureMainRenderer();
        ::Render::ViewportWindow *createRenderer();
        void handleSettingChanged(const UI::SettingsChangePayload& change);
        void applyRenderSettings(::Render::ViewportWindow& renderer) const;
        QString normalizedName(const QString& name) const;
        bool isNameAvailable(const QString& name, UI::DocumentID excludedDocumentId = 0) const;

        QVector<UI::DocumentInfo> documents_;
        QStringList recentFilePaths_;
        QHash<UI::DocumentID, DocumentRevision> documentRevisions_;
        QSet<UI::DocumentID> mainEditorDocumentIds_;
        QSet<UI::DocumentID> lightEditorDocumentIds_;
        QHash<UI::DocumentID, QPointer<::Render::ViewportWindow>> lightRenderers_;
        QPointer<::Render::ViewportWindow> mainRenderer_;
        SettingsStore settingsStore_;
        UI::SettingsData settings_;
        UI::DocumentID activeMainDocumentId_{0};
        UI::DocumentID nextDocumentId_{1};
        bool started_{false};
        UI::UIManager uiManager_;
        UI::NotificationManager notificationManager_;
        QHash<UI::DocumentID, CloseIntent> pendingCloseIntents_;
        QHash<UI::DocumentID, PendingSave> pendingSaves_;
        QQueue<UI::DocumentID> applicationCloseQueue_;
        bool applicationClosePending_{false};
    };
}

#endif // OURPAINT_APP_UICONTROLLER_H
