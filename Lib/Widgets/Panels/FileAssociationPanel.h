#ifndef OURPAINT_UI_FILEASSOCIATIONPANEL_H
#define OURPAINT_UI_FILEASSOCIATIONPANEL_H

#include "BaseFramelessPanel.h"

#include <QString>

class QCheckBox;
class QCloseEvent;
class QKeyEvent;

namespace UI {
    class FileAssociationPanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit FileAssociationPanel(QString fileExtension, QWidget *parent = nullptr);

    signals:
        void choiceMade(bool registerAssociation, bool dontAskAgain);

    protected:
        void closeEvent(QCloseEvent *event) override;
        void keyPressEvent(QKeyEvent *event) override;

    private:
        void choose(bool registerAssociation);

        QString fileExtension_;
        QCheckBox *dontAskAgain_{nullptr};
        bool choiceCompleted_{false};
    };
}

#endif // OURPAINT_UI_FILEASSOCIATIONPANEL_H
