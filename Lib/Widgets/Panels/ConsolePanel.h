#ifndef OURPAINT_UI_CONSOLEPANEL_H
#define OURPAINT_UI_CONSOLEPANEL_H

#include "BaseFramelessPanel.h"

namespace UI {
    class ConsolePanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit ConsolePanel(QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_CONSOLEPANEL_H
