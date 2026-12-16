#ifndef OURPAINT_UI_FILEMENU_H
#define OURPAINT_UI_FILEMENU_H

#include "BaseMenu.h"
#include "../Actions/ActionSystem.h"

class QFont;

namespace UI {
    class FileMenu final : public BaseMenu {
    public:
        explicit FileMenu(ActionSystem& actionSystem, QWidget *parent = nullptr);
        int itemContentWidth(const QFont& font) const;
        int panelWidth(const QFont& font) const;
    };
}

#endif // OURPAINT_UI_FILEMENU_H
