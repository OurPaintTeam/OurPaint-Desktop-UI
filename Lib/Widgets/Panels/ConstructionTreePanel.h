#ifndef OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
#define OURPAINT_UI_CONSTRUCTIONTREEPANEL_H

#include "BaseFramelessPanel.h"

namespace UI {
    class ConstructionTreePanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit ConstructionTreePanel(QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
