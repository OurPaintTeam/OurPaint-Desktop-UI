#ifndef OURPAINT_UI_CONSTRAINTMENUBUTTON_H
#define OURPAINT_UI_CONSTRAINTMENUBUTTON_H

#include "ToolActionButton.h"

namespace UI {
    class BaseConstraintMenu;

    class ConstraintMenuButton final : public ToolActionButton {
        Q_OBJECT

    public:
        ConstraintMenuButton(ConstraintType initialConstraint, BaseConstraintMenu *menu, QWidget *parent = nullptr);
        bool setActiveAction(const SketchAction& action) override;
        bool setConstraintEnabled(ConstraintType constraint, bool enabled);
        bool setConstraintVisible(ConstraintType constraint, bool visible);
        bool hasVisibleConstraints() const;

    protected:
        bool actionCanBeActivated() const override;
    };
}

#endif // OURPAINT_UI_CONSTRAINTMENUBUTTON_H
