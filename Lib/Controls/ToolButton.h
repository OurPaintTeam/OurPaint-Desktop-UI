#ifndef OURPAINT_UI_TOOLBUTTON_H
#define OURPAINT_UI_TOOLBUTTON_H

#include <QToolButton>

#include "ButtonName.h"

namespace UI {
enum class ButtonVariant;
struct ButtonStyle;

QIcon buttonIcon(ButtonName name);

class ToolButton final : public QToolButton {
    Q_OBJECT

public:
    explicit ToolButton(ButtonName name, QWidget *parent = nullptr);

    ButtonName buttonName() const;
    void setButtonName(ButtonName name);
    void setButtonStyle(ButtonVariant variant);
    const ButtonStyle *buttonStyle() const { return style_; }
    void setNativeHover(bool hovered);

protected:
    void initStyleOption(QStyleOptionToolButton *option) const override;

private:
    ButtonName name_;
    const ButtonStyle *style_{};
    bool nativeHover_{false};
};
}  // namespace UI

#endif  // OURPAINT_UI_TOOLBUTTON_H
