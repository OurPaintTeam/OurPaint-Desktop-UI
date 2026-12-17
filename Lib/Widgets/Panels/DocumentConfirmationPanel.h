#ifndef OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H
#define OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H

#include "ModalPanel.h"
#include "../../Documents/DocumentInfo.h"

class QEvent;
#ifndef OURPAINT_WASM
class QCloseEvent;
#endif
class QLabel;
#ifndef OURPAINT_WASM
class QLineEdit;
#endif

namespace UI {
    class DocumentConfirmationPanel final : public ModalPanel {
        Q_OBJECT

    public:
#ifdef OURPAINT_WASM
        enum class Operation { Delete = 1 };
#else
        enum class Operation { SavePath, Delete };
#endif

        DocumentConfirmationPanel(Operation operation, const DocumentInfo& document, QWidget *parent);
#ifndef OURPAINT_WASM
        void setValidationError(const QString& message);
#endif

    signals:
        void confirmed(UI::DocumentID documentId, const QString& path);
#ifndef OURPAINT_WASM
        void discarded(UI::DocumentID documentId);
        void cancelled(UI::DocumentID documentId);
#endif

    protected:
        void changeEvent(QEvent *event) override;
#ifndef OURPAINT_WASM
        void closeEvent(QCloseEvent *event) override;
#endif

    private:
#ifndef OURPAINT_WASM
        void addPathInput();
        void browseForDirectory();
#endif
        void confirm();
#ifndef OURPAINT_WASM
        void discard();
#endif
        void updatePrompt();
        void updateDeletePanelSize();

        Operation operation_;
        DocumentInfo document_;
        QLabel *promptLabel_{nullptr};
#ifndef OURPAINT_WASM
        QLabel *documentNameLabel_{nullptr};
        QLabel *errorLabel_{nullptr};
        QLineEdit *pathInput_{nullptr};
        bool confirmed_{false};
#endif
    };
}

#endif // OURPAINT_UI_DOCUMENTCONFIRMATIONPANEL_H
