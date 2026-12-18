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
        void renameDocument(const QString& path, const QString& newName);

    signals:
        void openDocumentFileRequested();
        void createFileRequested(const QString& name);
        void documentOpenRequested(const QString& path);
        void documentDeleteRequested(const QString& path);
        void documentRenameRequested(const QString& path, const QString& newName);
        void documentDownloadRequested(const QString& path);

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
        QHash<QString, DocumentFileWidget *> documentWidgets_;
        QHash<QString, DocumentFileInfo> documentInfos_;
        DocumentFileWidget *selectedDocumentWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_DOCUMENTLOADERWIDGET_H
