#ifndef OURPAINT_UI_EXPORTMENU_H
#define OURPAINT_UI_EXPORTMENU_H

#include "BaseMenu.h"
#include "../Actions/ActionSystem.h"

namespace UI {
    class ExportMenu final : public BaseMenu {
    public:
        explicit ExportMenu(ActionSystem& actionSystem, QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_EXPORTMENU_H
