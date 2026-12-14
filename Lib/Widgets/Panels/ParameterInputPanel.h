#ifndef OURPAINT_UI_PARAMETERINPUTPANEL_H
#define OURPAINT_UI_PARAMETERINPUTPANEL_H

#include "ModalPanel.h"
#include "../../Controls/SketchToolTypes.h"
#include "../../Documents/DocumentInfo.h"

class QEvent;
class QLabel;
class QLineEdit;

namespace UI {
    class ParameterInputPanel final : public ModalPanel {
        Q_OBJECT

    public:
        ParameterInputPanel(DocumentID documentId, ConstraintType constraint,
                            QWidget *parent = nullptr);

    signals:
        void parameterAccepted(UI::DocumentID documentId, UI::ConstraintType constraint,
                               double value);

    protected:
        void changeEvent(QEvent *event) override;

    private:
        void acceptParameter();
        void updateConstraintName();

        DocumentID documentId_{0};
        ConstraintType constraint_;
        QLabel *constraintLabel_{nullptr};
        QLineEdit *valueInput_{nullptr};
    };
}

#endif // OURPAINT_UI_PARAMETERINPUTPANEL_H
