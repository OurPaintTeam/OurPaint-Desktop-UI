#ifndef OURPAINT_UI_BASEEDITORPAGE_H
#define OURPAINT_UI_BASEEDITORPAGE_H

#include "BasePage.h"

class QWidget;
#ifndef OURPAINT_WASM
class QOpenGLWidget;
#endif
class QVBoxLayout;
class QWindow;

namespace UI {
    class StatisticsWidget;
    class WorkspaceWidget;
    class BaseEditorPage : public BasePage {
    public:
        void setDofValue(quint64 value);
#ifndef OURPAINT_WASM
        void setQOpenGLRender(QOpenGLWidget *renderWidget);
#endif
        void setQWindowRender(QWindow *renderWindow);
        void clearRender();

    protected:
        explicit BaseEditorPage(WidgetName name, QWidget *parent = nullptr);
        void addWorkspaceHeaderWidget(QWidget *widget);
        void addWorkspaceControl(QWidget *widget, int horizontalInset);

    private:
        QVBoxLayout *workspaceControlsLayout_{nullptr};
        WorkspaceWidget *workspaceWidget_{nullptr};
        StatisticsWidget *statisticsWidget_{nullptr};
    };
}

#endif // OURPAINT_UI_BASEEDITORPAGE_H
