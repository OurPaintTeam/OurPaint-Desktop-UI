#ifndef OURPAINT_UI_UNSAVEDCHANGESPANEL_H
#define OURPAINT_UI_UNSAVEDCHANGESPANEL_H

#include "ModalPanel.h"
#include "../../Documents/DocumentInfo.h"
#include "../../Documents/UnsavedChangesChoice.h"

class QCloseEvent;
class QEvent;
class QLabel;

namespace UI {
    class UnsavedChangesPanel final : public ModalPanel {
        Q_OBJECT

    public:
        explicit UnsavedChangesPanel(const DocumentInfo& document, QWidget *parent);

    signals:
        void choiceMade(UI::DocumentID documentId, UI::UnsavedChangesChoice choice);

    protected:
        void closeEvent(QCloseEvent *event) override;
        void changeEvent(QEvent *event) override;

    private:
        void choose(UnsavedChangesChoice choice);
        void updatePrompt();

        DocumentID documentId_{0};
        QString documentName_;
        QLabel *promptLabel_{nullptr};
        QLabel *documentNameLabel_{nullptr};
        bool choiceEmitted_{false};
    };
}

#endif // OURPAINT_UI_UNSAVEDCHANGESPANEL_H
