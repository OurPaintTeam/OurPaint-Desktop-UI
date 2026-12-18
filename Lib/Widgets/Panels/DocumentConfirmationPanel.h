#ifndef OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H
#define OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H

#include "ModalPanel.h"
#include "../../Documents/DocumentInfo.h"

class QEvent;
class QCloseEvent;
class QLabel;
class QLineEdit;

namespace UI {
    class DocumentConfirmationPanel final : public ModalPanel {
        Q_OBJECT

    public:
        enum class Operation { SavePath, Download, Delete };

        DocumentConfirmationPanel(Operation operation, const DocumentInfo& document, QWidget *parent);
        void setValidationError(const QString& message);

    signals:
        void confirmed(UI::DocumentID documentId, const QString& path);
        void downloadConfirmed(UI::DocumentID documentId);
        void discarded(UI::DocumentID documentId);
        void cancelled(UI::DocumentID documentId);

    protected:
        void changeEvent(QEvent *event) override;
        void closeEvent(QCloseEvent *event) override;

    private:
        void addPathInput();
        void browseForDirectory();
        void confirm();
        void discard();
        void updatePrompt();
        void updateDeletePanelSize();

        Operation operation_;
        DocumentInfo document_;
        QLabel *promptLabel_{nullptr};
        QLabel *documentNameLabel_{nullptr};
        QLabel *errorLabel_{nullptr};
        QLineEdit *pathInput_{nullptr};
        bool confirmed_{false};
    };
}

#endif // OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H
