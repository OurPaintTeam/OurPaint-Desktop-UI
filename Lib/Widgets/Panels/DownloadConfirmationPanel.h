#ifndef OURPAINT_UI_DOWNLOADCONFIRMATIONPANEL_H
#define OURPAINT_UI_DOWNLOADCONFIRMATIONPANEL_H

#include "ModalPanel.h"

namespace UI {
    class DownloadConfirmationPanel final : public ModalPanel {
        Q_OBJECT

    public:
        explicit DownloadConfirmationPanel(bool all, QWidget *parent);

    signals:
        void confirmed();
    };
}

#endif // OURPAINT_UI_DOWNLOADCONFIRMATIONPANEL_H
