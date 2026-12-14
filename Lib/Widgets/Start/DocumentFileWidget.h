#ifndef OURPAINT_UI_DOCUMENTFILEWIDGET_H
#define OURPAINT_UI_DOCUMENTFILEWIDGET_H

#include "../../Documents/DocumentInfo.h"

#include <QWidget>
#include <QPointer>

class QEnterEvent;
class QEvent;
class QLabel;
class QLineEdit;
class QMouseEvent;
class QPaintEvent;
class QStackedWidget;

namespace UI {
    class DocumentConfirmationPanel;

    class DocumentFileWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit DocumentFileWidget(const DocumentInfo& document, QWidget *parent = nullptr);

        DocumentID documentId() const;
        void setDocumentPath(const QString& path);
        void setDocumentName(const QString& name);
        void setSelected(bool selected);

    protected:
        bool eventFilter(QObject *watched, QEvent *event) override;
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void paintEvent(QPaintEvent *event) override;

    signals:
        void activated(UI::DocumentID documentId);
        void deleteRequested(UI::DocumentID documentId);
        void renameRequested(UI::DocumentID documentId, const QString& newName);

    private:
        void beginNameEdit();
        void submitNameEdit();
        void cancelNameEdit();
        void showDeleteConfirmation();

        DocumentID documentId_{0};
        QString documentName_;
        QStackedWidget *nameStack_{nullptr};
        QLabel *pathLabel_{nullptr};
        QLabel *nameLabel_{nullptr};
        QLineEdit *nameEditor_{nullptr};
        QPointer<DocumentConfirmationPanel> deleteConfirmationPanel_;
        bool nameEditing_{false};
        bool hovered_{false};
        bool selected_{false};
    };
}

#endif // OURPAINT_UI_DOCUMENTFILEWIDGET_H
