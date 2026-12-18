#ifndef OURPAINT_UI_TOOLACTIONBUTTON_H
#define OURPAINT_UI_TOOLACTIONBUTTON_H

#include "SketchToolTypes.h"

#include <QPointer>
#include <QToolButton>

class QContextMenuEvent;
class QEnterEvent;
class QMenu;
class QMouseEvent;
class QTimer;

namespace UI {
    class ConstraintToolTipPanel;

    class ToolActionButton : public QToolButton {
        Q_OBJECT

    public:
        explicit ToolActionButton(SketchAction action, QWidget *parent = nullptr);

        const SketchAction& action() const;
        void setAction(SketchAction action);
        virtual bool setActiveAction(const SketchAction& action);

    signals:
        void actionActivated(SketchAction action);

    protected:
        void nextCheckState() override;
        virtual bool actionCanBeActivated() const;
        void setSelectionMenu(QMenu *menu);
        QMenu *selectionMenu() const;
        void mousePressEvent(QMouseEvent *event) override;
        void mouseReleaseEvent(QMouseEvent *event) override;
        void contextMenuEvent(QContextMenuEvent *event) override;
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void changeEvent(QEvent *event) override;

    private:
        void updateToolTip();
        void showConstraintToolTip();
        SketchAction action_;
        QPointer<QMenu> selectionMenu_;
        ConstraintToolTipPanel *constraintToolTip_{nullptr};
        QTimer *constraintToolTipShowTimer_{nullptr};
    };

    class ConstraintOptionToolButton final : public QToolButton {
        Q_OBJECT

    public:
        explicit ConstraintOptionToolButton(ConstraintOption option, QWidget *parent = nullptr);
        ConstraintOption option() const;
        void setOptionEnabled(bool enabled);

    signals:
        void optionToggled(UI::ConstraintOption option, bool enabled);

    protected:
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void changeEvent(QEvent *event) override;

    private:
        void updateOptionText();
        void showConstraintToolTip();
        ConstraintOption option_;
        ConstraintToolTipPanel *constraintToolTip_{nullptr};
        QTimer *constraintToolTipShowTimer_{nullptr};
    };
}

#endif // OURPAINT_UI_TOOLACTIONBUTTON_H
