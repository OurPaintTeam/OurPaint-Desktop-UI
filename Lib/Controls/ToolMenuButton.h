#ifndef OURPAINT_UI_TOOLMENUBUTTON_H
#define OURPAINT_UI_TOOLMENUBUTTON_H

#include "ToolActionButton.h"

namespace UI {
    class BaseToolsMenu;

    class ToolMenuButton final : public ToolActionButton {
        Q_OBJECT

    public:
        ToolMenuButton(PrimitiveType initialTool, BaseToolsMenu *menu, QWidget *parent = nullptr);
        bool setActiveAction(const SketchAction& action) override;
        bool setPrimitiveEnabled(PrimitiveType type, bool enabled);
        bool setPrimitiveVisible(PrimitiveType type, bool visible);
        bool hasVisiblePrimitives() const;

    protected:
        bool actionCanBeActivated() const override;
    };
}

#endif // OURPAINT_UI_TOOLMENUBUTTON_H
