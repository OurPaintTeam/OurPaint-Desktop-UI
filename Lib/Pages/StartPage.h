#ifndef OURPAINT_UI_STARTPAGE_H
#define OURPAINT_UI_STARTPAGE_H

#include "BasePage.h"
#include "../Documents/DocumentInfo.h"

#include <QVector>

namespace UI {
    class ActionSystem;
    class DocumentLoaderWidget;

    class StartPage final : public BasePage {
        Q_OBJECT

    public:
        explicit StartPage(ActionSystem& actions, QWidget *parent = nullptr);
        void setDocuments(const QVector<DocumentInfo>& documents);
        void renameDocument(DocumentID documentId, const QString& newName);

    private:
        DocumentLoaderWidget *documentLoader_{nullptr};
    };
}

#endif // OURPAINT_UI_STARTPAGE_H
