#ifndef OURPAINT_UI_BASECONSTRAINTMENU_H
#define OURPAINT_UI_BASECONSTRAINTMENU_H

#include "BaseMenu.h"
#include "../Controls/SketchToolTypes.h"

#include <QHash>
#include <QVector>
#include <span>
#include <optional>

class QAction;
class QEvent;
class QTimer;

namespace UI {
    class ConstraintToolTipPanel;

    class BaseConstraintMenu : public BaseMenu {
        Q_OBJECT

    public:
        explicit BaseConstraintMenu(std::span<const ConstraintType> constraints, QWidget *parent = nullptr);
        void setCurrentConstraint(ConstraintType constraint);
        bool containsConstraint(ConstraintType constraint) const;
        bool isConstraintVisible(ConstraintType constraint) const;
        bool hasVisibleConstraints() const;
        std::optional<ConstraintType> firstVisibleConstraint() const;
        std::optional<ConstraintType> firstEnabledVisibleConstraint() const;
        bool isConstraintEnabled(ConstraintType constraint) const;
        bool setConstraintEnabled(ConstraintType constraint, bool enabled);
        bool setConstraintVisible(ConstraintType constraint, bool visible);

    signals:
        void constraintSelected(UI::ConstraintType constraint);

    protected:
        void changeEvent(QEvent *event) override;

    private:
        void showHoveredConstraintToolTip();

        QHash<QAction *, ConstraintType> actions_;
        QVector<QAction *> actionOrder_;
        QAction *hoveredAction_{nullptr};
        ConstraintType hoveredConstraint_{ConstraintType::Distance};
        ConstraintToolTipPanel *constraintToolTip_{nullptr};
        QTimer *constraintToolTipShowTimer_{nullptr};
    };
}

#endif // OURPAINT_UI_BASECONSTRAINTMENU_H
