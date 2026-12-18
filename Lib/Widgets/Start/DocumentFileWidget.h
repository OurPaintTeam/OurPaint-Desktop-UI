#ifndef OURPAINT_UI_DOCUMENTFILEWIDGET_H
#define OURPAINT_UI_DOCUMENTFILEWIDGET_H

#include "../../Documents/DocumentFileInfo.h"

#include <QWidget>
#ifndef OURPAINT_WASM
#include <QPointer>
#endif

class QEnterEvent;
#ifndef OURPAINT_WASM
class QEvent;
#endif
class QLabel;
#ifndef OURPAINT_WASM
class QLineEdit;
#endif
class QMouseEvent;
class QPaintEvent;
#ifndef OURPAINT_WASM
class QStackedWidget;
#endif

namespace UI {
#ifndef OURPAINT_WASM
    class DocumentConfirmationPanel;
#endif

    class DocumentFileWidget final : public QWidget {
        Q_OBJECT

    public:
        explicit DocumentFileWidget(const DocumentFileInfo& document, QWidget *parent = nullptr);

        void setDocumentPath(const QString& path);
        void setDocumentName(const QString& name);
        void setSelected(bool selected);

    protected:
#ifndef OURPAINT_WASM
        bool eventFilter(QObject *watched, QEvent *event) override;
#endif
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void mousePressEvent(QMouseEvent *event) override;
        void paintEvent(QPaintEvent *event) override;

    signals:
        void activated(const QString& path);
#ifndef OURPAINT_WASM
        void deleteRequested(const QString& path);
        void renameRequested(const QString& path, const QString& newName);
#endif

    private:
#ifndef OURPAINT_WASM
        void beginNameEdit();
        void submitNameEdit();
        void cancelNameEdit();
        void showDeleteConfirmation();
#endif

        QString documentPath_;
        QString documentName_;
#ifndef OURPAINT_WASM
        QStackedWidget *nameStack_{nullptr};
#endif
        QLabel *pathLabel_{nullptr};
        QLabel *nameLabel_{nullptr};
#ifndef OURPAINT_WASM
        QLineEdit *nameEditor_{nullptr};
        QPointer<DocumentConfirmationPanel> deleteConfirmationPanel_;
        bool nameEditing_{false};
#endif
        bool hovered_{false};
        bool selected_{false};
    };
}

#endif // OURPAINT_UI_DOCUMENTFILEWIDGET_H
