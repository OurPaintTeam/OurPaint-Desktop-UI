#ifndef OURPAINT_UI_ABOUTMENU_H
#define OURPAINT_UI_ABOUTMENU_H

#include "BaseMenu.h"
#include "../Actions/ActionSystem.h"

namespace UI {
    class AboutMenu final : public BaseMenu {
    public:
        explicit AboutMenu(ActionSystem& actionSystem, QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_ABOUTMENU_H
