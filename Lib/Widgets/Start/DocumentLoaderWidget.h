#ifndef OURPAINT_UI_DOCUMENTLOADERWIDGET_H
#define OURPAINT_UI_DOCUMENTLOADERWIDGET_H

#include "../../Documents/DocumentInfo.h"
#include "../ThemePanelWidget.h"

#include <QHash>
#include <QVector>

class QEvent;
class QLabel;
class QLineEdit;
class QPaintEvent;
class QScrollArea;
class QStackedWidget;
class QVBoxLayout;

namespace UI {
    class DocumentFileWidget;
    class ToolButton;

    class DocumentLoaderWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit DocumentLoaderWidget(QWidget *parent = nullptr);

        void setDocuments(const QVector<DocumentInfo>& documents);
        void renameDocument(DocumentID documentId, const QString& newName);

    signals:
        void openDocumentFileRequested();
        void createFileRequested(const QString& name);
        void documentSelected(UI::DocumentID documentId);
        void documentDeleteRequested(UI::DocumentID documentId);
        void documentRenameRequested(UI::DocumentID documentId, const QString& newName);

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        DocumentFileWidget *createRow(const DocumentInfo& document);
        void applyProjectFilter();

        QLineEdit *projectSearchInput_{nullptr};
        QLabel *emptyStateLabel_{nullptr};
        QLabel *noMatchingProjectsLabel_{nullptr};
        QStackedWidget *documentStack_{nullptr};
        QScrollArea *documentScrollArea_{nullptr};
        QVBoxLayout *documentsLayout_{nullptr};
        QHash<DocumentID, DocumentFileWidget *> documentWidgets_;
        QHash<DocumentID, DocumentInfo> documentInfos_;
        DocumentFileWidget *selectedDocumentWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_DOCUMENTLOADERWIDGET_H
