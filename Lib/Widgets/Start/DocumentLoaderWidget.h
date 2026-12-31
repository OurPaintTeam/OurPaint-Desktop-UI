#ifndef OURPAINT_UI_DOCUMENTLOADERWIDGET_H
#define OURPAINT_UI_DOCUMENTLOADERWIDGET_H

#include <QPointer>
#include <QVector>

#include "../../Documents/DocumentFileInfo.h"
#include "../ThemePanelWidget.h"

class QEvent;
class QLabel;
class QLineEdit;
class QPaintEvent;
class QStackedWidget;

namespace UI {
namespace Detail {
class ProjectListModel;
class ProjectListView;
}  // namespace Detail
class DocumentConfirmationPanel;

class DocumentLoaderWidget final : public ThemePanelWidget {
    Q_OBJECT

public:
    explicit DocumentLoaderWidget(QWidget *parent = nullptr);

    void setDocuments(const QVector<DocumentFileInfo> &documents);
    void renameDocument(const QString &path, const QString &newName);

signals:
    void openDocumentFileRequested();
    void createFileRequested(const QString &name);
    void documentOpenRequested(const QString &path);
    void documentDeleteRequested(const QString &path);
    void documentRenameRequested(const QString &path, const QString &newName);
    void documentDownloadRequested(const QString &path);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void restoreView();
    void confirmDeletion(const QString &path, const QString &name);
    void applyProjectFilter();

    QLineEdit *projectSearchInput_{nullptr};
    QLabel *emptyStateLabel_{nullptr};
    QLabel *noMatchingProjectsLabel_{nullptr};
    QStackedWidget *documentStack_{nullptr};
    Detail::ProjectListView *documentScrollArea_{nullptr};
    Detail::ProjectListModel *projects_{nullptr};
    QPointer<DocumentConfirmationPanel> deletePanel_;
    QString selectedPath_;
    int scrollPosition_{0};
};
}  // namespace UI

#endif  // OURPAINT_UI_DOCUMENTLOADERWIDGET_H
