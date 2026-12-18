#ifndef OURPAINT_UI_CONSTRAINTTOOLTIPPANEL_H
#define OURPAINT_UI_CONSTRAINTTOOLTIPPANEL_H

#include "../../Controls/SketchToolTypes.h"

#include <QWidget>

class QLabel;
class QFrame;
class QMovie;
class QTimer;
class QEvent;
class QEnterEvent;
class QHideEvent;
class QPaintEvent;
class QRect;

namespace UI {
    class ConstraintToolTipPanel final : public QWidget {
        Q_OBJECT

    public:
        explicit ConstraintToolTipPanel(QWidget *parent = nullptr);
        void showFor(ConstraintType constraint, QWidget *anchor);
        void showFor(ConstraintOption option, QWidget *anchor);
        void showForMenuAction(ConstraintType constraint, const QRect& menuGlobalRect,
                               const QRect& actionGlobalRect);
        void scheduleHide();
        void cancelHide();

    protected:
        void enterEvent(QEnterEvent *event) override;
        void leaveEvent(QEvent *event) override;
        void hideEvent(QHideEvent *event) override;
        void paintEvent(QPaintEvent *event) override;
        void changeEvent(QEvent *event) override;

    private:
        void updateContent();
        void updatePosition(QWidget *anchor);
        void updateMenuActionPosition(const QRect& menuGlobalRect, const QRect& actionGlobalRect);
        void updatePaletteColors();

        ConstraintType constraint_{ConstraintType::Distance};
        std::optional<ConstraintOption> option_;
        QLabel *animationLabel_{nullptr};
        QFrame *textFrame_{nullptr};
        QLabel *nameLabel_{nullptr};
        QLabel *descriptionLabel_{nullptr};
        QLabel *shortcutTitleLabel_{nullptr};
        QLabel *shortcutValueLabel_{nullptr};
        QMovie *movie_{nullptr};
        QTimer *hideTimer_{nullptr};
    };
}

#endif // OURPAINT_UI_CONSTRAINTTOOLTIPPANEL_H
