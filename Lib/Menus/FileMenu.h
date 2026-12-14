#ifndef OURPAINT_UI_FILEMENU_H
#define OURPAINT_UI_FILEMENU_H

#include "BaseMenu.h"
#include "../Actions/ActionSystem.h"

namespace UI {
    class FileMenu final : public BaseMenu {
    public:
        explicit FileMenu(ActionSystem& actionSystem, QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_FILEMENU_H
