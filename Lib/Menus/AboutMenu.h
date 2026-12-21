#ifndef OURPAINT_UI_ABOUTMENU_H
#define OURPAINT_UI_ABOUTMENU_H

#include "../Actions/ActionSystem.h"
#include "BaseMenu.h"

namespace UI {
class AboutMenu final : public BaseMenu {
public:
    explicit AboutMenu(ActionSystem& actionSystem, QWidget* parent = nullptr);
};
}  // namespace UI

#endif  // OURPAINT_UI_ABOUTMENU_H
