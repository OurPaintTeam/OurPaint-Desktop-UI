#ifndef OURPAINT_UI_ORIENTATIONMENU_H
#define OURPAINT_UI_ORIENTATIONMENU_H

#include "BaseConstraintMenu.h"

namespace UI {
class OrientationMenu final : public BaseConstraintMenu {
public:
    explicit OrientationMenu(QWidget *parent = nullptr);
};
}  // namespace UI

#endif  // OURPAINT_UI_ORIENTATIONMENU_H
