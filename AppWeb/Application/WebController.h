#ifndef OURPAINT_APP_WEBCONTROLLER_H
#define OURPAINT_APP_WEBCONTROLLER_H

#include <Application/UIManager.h>

#include <QHash>
#include <QByteArray>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QSet>
#include <QVector>

class QWindow;

namespace AppUI {
    class WebController final : public QObject {
        Q_OBJECT

    public:
        WebController();
        void start();
        void restoreStoredDocument(UI::DocumentID documentId, const QString& path,
                                   const QString& name, const QByteArray& contents);

    signals:
        void activeDocumentChanged(UI::DocumentID documentId);
        void constraintParameterAccepted(UI::DocumentID documentId,
                                         UI::ConstraintType constraint, double value);
        void scriptFileOpenRequested(const QString& fileName, const QByteArray& contents);

    private:
        using DocumentIterator = QVector<UI::DocumentInfo>::iterator;
        using ConstDocumentIterator = QVector<UI::DocumentInfo>::const_iterator;

        DocumentIterator findDocument(UI::DocumentID documentId);
        ConstDocumentIterator findDocument(UI::DocumentID documentId) const;
        void createDemoDocuments();
        void createDocument(const QString& requestedName = {});
        void importDocument(const QString& fileName, const QByteArray& contents);
        void openDocument(UI::DocumentID documentId);
        void detachDocument(UI::DocumentID documentId);
        void returnDocumentToMain(UI::DocumentID documentId);
        void closeDocument(UI::DocumentID documentId);
        void deleteDocument(UI::DocumentID documentId);
        void renameDocument(const UI::DocumentRenamePayload& request);
        void updateSettings(const UI::SettingsChangePayload& change);
        void handleActionRequest(const UI::ActionRequest& request);
        void handleActiveDocumentChanged(UI::DocumentID documentId);
        void handleSavePathSelected(UI::DocumentID documentId, const QString& fullPath);
        void handleDocumentFileOpened(const QString& fileName, const QByteArray& contents);
        void handleDownloadConfirmed(UI::DocumentID documentId);
        void downloadDocument(UI::DocumentID documentId);
        void downloadAllDocuments();
        void addRecentFile(const QString& path);
        void persistDocument(const UI::DocumentInfo& document);
        UI::DocumentInfo *findDocumentByPath(const QString& path);
        void handleLightEditorClosed(UI::DocumentID documentId);
        void refreshStartPageDocuments();

        UI::UIManager uiManager_;
        UI::SettingsData settings_;
        QVector<UI::DocumentInfo> documents_;
        QHash<UI::DocumentID, QByteArray> documentContents_;
        QStringList recentFilePaths_;
        QHash<UI::DocumentID, QPointer<QWindow>> lightRenderWindows_;
        QSet<UI::DocumentID> detachedDocumentIds_;
        UI::DocumentID activeDocumentId_{0};
        UI::DocumentID nextDocumentId_{1};
        bool started_{false};
    };
}

#endif // OURPAINT_APP_WEBCONTROLLER_H
