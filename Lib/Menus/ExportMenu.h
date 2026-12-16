#ifndef OURPAINT_UI_EXPORTMENU_H
#define OURPAINT_UI_EXPORTMENU_H

#include "BaseMenu.h"
#include "../Actions/ActionSystem.h"

class QShowEvent;

namespace UI {
    class ExportMenu final : public BaseMenu {
    public:
        explicit ExportMenu(ActionSystem& actionSystem, QWidget *parent = nullptr);

    protected:
        void showEvent(QShowEvent *event) override;
    };
}

#endif // OURPAINT_UI_EXPORTMENU_H
