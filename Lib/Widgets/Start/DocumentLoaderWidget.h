#ifndef OURPAINT_UI_DOCUMENTLOADERWIDGET_H
#define OURPAINT_UI_DOCUMENTLOADERWIDGET_H

#include "../../Documents/DocumentFileInfo.h"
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

        void setDocuments(const QVector<DocumentFileInfo>& documents);
#ifdef OURPAINT_WASM
        void renameDocument(DocumentID documentId, const QString& newName);
#else
        void renameDocument(const QString& path, const QString& newName);
#endif

    signals:
        void openDocumentFileRequested();
        void createFileRequested(const QString& name);
#ifdef OURPAINT_WASM
        void documentOpenRequested(UI::DocumentID documentId);
#else
        void documentOpenRequested(const QString& path);
#endif
#ifndef OURPAINT_WASM
        void documentDeleteRequested(const QString& path);
        void documentRenameRequested(const QString& path, const QString& newName);
#endif

    protected:
        void paintEvent(QPaintEvent *event) override;

    private:
        DocumentFileWidget *createRow(const DocumentFileInfo& document);
        void applyProjectFilter();

        QLineEdit *projectSearchInput_{nullptr};
        QLabel *emptyStateLabel_{nullptr};
        QLabel *noMatchingProjectsLabel_{nullptr};
        QStackedWidget *documentStack_{nullptr};
        QScrollArea *documentScrollArea_{nullptr};
        QVBoxLayout *documentsLayout_{nullptr};
#ifdef OURPAINT_WASM
        QHash<DocumentID, DocumentFileWidget *> documentWidgets_;
        QHash<DocumentID, DocumentFileInfo> documentInfos_;
#else
        QHash<QString, DocumentFileWidget *> documentWidgets_;
        QHash<QString, DocumentFileInfo> documentInfos_;
#endif
        DocumentFileWidget *selectedDocumentWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_DOCUMENTLOADERWIDGET_H
