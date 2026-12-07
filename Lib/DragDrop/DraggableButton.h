#ifndef OURPAINT_DESKTOP_UI_DRAGGABLE_BUTTON_H
#define OURPAINT_DESKTOP_UI_DRAGGABLE_BUTTON_H
#include <QPushButton>

namespace UI {
    class DraggableButton final : public QPushButton {
        Q_OBJECT

    public:
        explicit DraggableButton(const QString& text,
                                 QWidget *parent = nullptr);
        DraggableButton(const QIcon& icon, QWidget *parent);

    signals:
        void rightClicked();

    protected:
        void mousePressEvent(QMouseEvent *e) override;
    };
} // namespace UI

#endif //OURPAINT_DESKTOP_UI_DRAGGABLE_BUTTON_H
