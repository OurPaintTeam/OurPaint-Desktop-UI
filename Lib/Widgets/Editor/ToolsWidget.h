#ifndef OURPAINT_UI_TOOLSWIDGET_H
#define OURPAINT_UI_TOOLSWIDGET_H

#include "../../Controls/SketchToolTypes.h"
#include "../../Controls/ToolActionButton.h"
#include "../ThemePanelWidget.h"

#include <QVector>

namespace UI {
    class SnapToolButton;
}

class QButtonGroup;
class QStackedWidget;

namespace UI {
    class ResponsiveToolStrip;

    class ToolsWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit ToolsWidget(QWidget *parent = nullptr);

        void setConstraintButtonsVisible(const QVector<ConstraintType>& constraints, bool visible);
        void setToolButtonsHighlighted(const QVector<SketchAction>& actions, bool highlighted);
        void setSketchActionsEnabled(const QVector<SketchAction>& actions, bool enabled);
        void setSketchActionsVisible(const QVector<SketchAction>& actions, bool visible);
        void setSketchActionsActive(const QVector<SketchAction>& actions, bool active);
        void setStackPage(ToolStackPage page);
        void setSnapToolActive(SnapTool option, bool active);
        void setSnapToolsEnabled(bool enabled);
        ToolStackPage stackPage() const;

    signals:
        void stackPageChanged(ToolStackPage page);
        void toolActivated(SketchAction action);
        void snapToolToggled(UI::SnapTool option, bool enabled);

    private:
        QButtonGroup *buttonGroup_{nullptr};
        QStackedWidget *pageStack_{nullptr};
        ResponsiveToolStrip *sketchingToolStrip_{nullptr};
        QVector<SnapToolButton *> snapToolButtons_;
    };
}

#endif // OURPAINT_UI_TOOLSWIDGET_H
