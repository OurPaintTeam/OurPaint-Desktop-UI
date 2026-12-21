#ifndef OURPAINT_UI_EXPORTMENU_H
#define OURPAINT_UI_EXPORTMENU_H

#include "../Actions/ActionSystem.h"
#include "BaseMenu.h"

class QShowEvent;

namespace UI {
class ExportMenu final : public BaseMenu {
public:
    explicit ExportMenu(ActionSystem &actionSystem, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;
};
}  // namespace UI

#endif  // OURPAINT_UI_EXPORTMENU_H
