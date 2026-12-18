#ifndef OURPAINT_APP_WEBCONTROLLER_H
#define OURPAINT_APP_WEBCONTROLLER_H

#include <Application/UIManager.h>

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QVector>

namespace AppUI {
    class WebController final : public QObject {
        Q_OBJECT

    public:
        WebController();
        void start();

    signals:
        void scriptFileOpenRequested(const QString& name, const QByteArray& contents);
        void activeDocumentChanged(UI::DocumentID documentId);
        void constraintParameterAccepted(UI::DocumentID documentId,
                                         UI::ConstraintType constraint, double value);

    private:
        using DocumentIterator = QVector<UI::DocumentInfo>::iterator;
        using ConstDocumentIterator = QVector<UI::DocumentInfo>::const_iterator;

        DocumentIterator findDocument(UI::DocumentID documentId);
        ConstDocumentIterator findDocument(UI::DocumentID documentId) const;
        void createDemoDocuments();
        void createDocument(const QString& requestedName = {});
        void openDocument(UI::DocumentID documentId);
        void openDocumentFile(const QString& fileName, const QByteArray& contents);
        void closeDocument(UI::DocumentID documentId);
        void renameDocument(const UI::DocumentRenamePayload& request);
        void updateSettings(const UI::SettingsChangePayload& change);
        void handleActionRequest(const UI::ActionRequest& request);
        void handleActiveDocumentChanged(UI::DocumentID documentId);
        void refreshStartPageDocuments();

        UI::UIManager uiManager_;
        UI::SettingsData settings_;
        QVector<UI::DocumentInfo> documents_;
        QHash<UI::DocumentID, QByteArray> importedDocuments_;
        UI::DocumentID nextDocumentId_{1};
        bool started_{false};
    };
}

#endif // OURPAINT_APP_WEBCONTROLLER_H
