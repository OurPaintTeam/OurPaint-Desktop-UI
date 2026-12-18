#ifndef OURPAINT_UI_TOOLNAVIGATIONWIDGET_H
#define OURPAINT_UI_TOOLNAVIGATIONWIDGET_H

#include "../../Controls/SketchToolTypes.h"
#include "../ThemePanelWidget.h"

class QButtonGroup;
class QEvent;
class QPaintEvent;
class QToolButton;

namespace UI {
    class ToolNavigationWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit ToolNavigationWidget(QWidget *parent = nullptr);
        void setDocumentTabsPanelVisible(bool visible);
        void setPageButtonEnabled(ToolStackPage page, bool enabled);
        void setPageButtonVisible(ToolStackPage page, bool visible);
        void setCurrentPage(ToolStackPage page);

    signals:
        void pageRequested(ToolStackPage page);

    protected:
        void paintEvent(QPaintEvent *event) override;
        void changeEvent(QEvent *event) override;

    private:
        QButtonGroup *buttonGroup_{nullptr};
        QToolButton *sketchingButton_{nullptr};
        QToolButton *appearanceButton_{nullptr};
        QToolButton *constraintButton_{nullptr};
        bool documentTabsPanelVisible_{true};
    };
}

#endif // OURPAINT_UI_TOOLNAVIGATIONWIDGET_H
