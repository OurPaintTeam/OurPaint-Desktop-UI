#ifndef OURPAINT_UI_DOCUMENTTABWIDGET_H
#define OURPAINT_UI_DOCUMENTTABWIDGET_H

#include "../../Documents/DocumentInfo.h"

#include <QWidget>

class QPushButton;
class QContextMenuEvent;
class QPaintEvent;
class QStackedWidget;
class QToolButton;

namespace UI {
    class RenameTabLineEdit;

    class DocumentTabWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit DocumentTabWidget(const DocumentInfo& document, QWidget *parent = nullptr);

        QString title() const;
        const DocumentInfo& document() const;
        QPushButton *nameButton() const;
        void beginRename();
        void cancelRename();
        void setDocumentName(const QString& name);
        void setDocumentInfo(const DocumentInfo& document);
        void setActive(bool active);
        bool isActive() const;

    signals:
        void activated(UI::DocumentTabWidget *tab);
        void nameSubmitted(UI::DocumentID documentId, const QString& name);
        void renameCanceled(UI::DocumentID documentId);
        void closeRequested(UI::DocumentID documentId);
        void contextMenuRequested(UI::DocumentTabWidget *tab, QPoint globalPosition);
#ifdef OURPAINT_WASM
        void dragMoved(UI::DocumentTabWidget *tab, QPoint globalPosition);
#else
        void dragMoved(UI::DocumentTabWidget *tab, QPoint globalPosition, bool detached);
        void dragFinished(UI::DocumentTabWidget *tab, QPoint globalPosition, bool detached);
#endif

    private:
        void contextMenuEvent(QContextMenuEvent *event) override;
        void paintEvent(QPaintEvent *event) override;
        void updateNameGeometry();

        DocumentInfo document_;
        QStackedWidget *nameStack_{nullptr};
        QPushButton *nameButton_{nullptr};
        RenameTabLineEdit *renameEditor_{nullptr};
        QToolButton *closeButton_{nullptr};
        bool active_{false};
    };
}

#endif // OURPAINT_UI_DOCUMENTTABWIDGET_H
