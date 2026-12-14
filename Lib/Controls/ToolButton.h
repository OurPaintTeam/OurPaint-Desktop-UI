#ifndef OURPAINT_UI_TOOLBUTTON_H
#define OURPAINT_UI_TOOLBUTTON_H

#include "ButtonName.h"

#include <QToolButton>

namespace UI {
    class ToolButton final : public QToolButton {
        Q_OBJECT

    public:
        explicit ToolButton(ButtonName name, QWidget *parent = nullptr);

        ButtonName buttonName() const;
        void setButtonName(ButtonName name);
        void setNativeHover(bool hovered);

    protected:
        void initStyleOption(QStyleOptionToolButton *option) const override;

    private:
        ButtonName name_;
        bool nativeHover_{false};
    };
}

#endif // OURPAINT_UI_TOOLBUTTON_H
