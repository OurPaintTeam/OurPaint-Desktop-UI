#ifndef OURPAINT_DESKTOP_UI_BASEEDITORPAGE_H
#define OURPAINT_DESKTOP_UI_BASEEDITORPAGE_H

#include <QString>

#include "BasePage.h"
#include "ToolbarNavigationWidget.h"

class QHBoxLayout;
class QLineEdit;
class QOpenGLWindow;
class QVBoxLayout;
class QWindow;

class QLabel;

namespace UI {
    class ToolbarNavigationWidget;
    enum class ConstraintType;
    enum class PrimitiveType;
    enum class ToolsType;
    class CommandConsole;
    class PainterWidget;
    class ToolBar;


    class BaseEditorPage : public BasePage {
        Q_OBJECT

    public:
        explicit BaseEditorPage(QWidget* parent = nullptr);
        qint64 activeID() const;
        ToolBar* getToolBar() const;
        CommandConsole* getCommandConsole() const;
        PainterWidget* getPainterWidget() const;
        UI::PainterWidget* getRenderWidget() const;
        QLabel* getStatisticsField() const;
        ~BaseEditorPage() override = default;

        void setQOpenGLPainter(QOpenGLWindow* engine) const;
        void setQWindowRender(QWindow* engine) const;
        void setActiveTool(ToolsType tool);
        void setActiveTool(PrimitiveType tool);
        void setHintConstraintTools(const QVector<ConstraintType>& vecTools);
        void setHintTool(ToolsType tool);
        void setHintTool(PrimitiveType tool);
        void setHintTool(ConstraintType tool);
        void setHintTools(const QVector<ToolsType>& tools);
        void setHintTools(const QVector<PrimitiveType>& tools);
        void setHintTools(const QVector<ConstraintType>& tools);
        void setHintAllTools();
        void takeOffHint();
        void setActiveTool(ConstraintType type);
        void setActiveID(const qint64 id);


    protected:
        void initBaseEditorPage();
        void onWorkspaceModeChanged(WorkspaceMode mode);
        QWidget* createWorkspacePage(QWidget* parent);
        virtual void initUI() = 0;

        QHBoxLayout* rootLayout_{nullptr};
        QVBoxLayout* centerLayout_{nullptr};
        QVBoxLayout* workspaceLayout_{nullptr};
        QVBoxLayout* painterLayout_{nullptr};
        QHBoxLayout* consoleLayout_{nullptr};

        QWidget* centerWidget_{nullptr};
        QWidget* painterWrapper_{nullptr};
        QWidget* consoleWrapper_{nullptr};

        ToolBar* toolBar_{nullptr};
        PainterWidget* painter_{nullptr};
        CommandConsole* console_{nullptr};
        qint64 activeID_{-1};

        ToolbarNavigationWidget* navigationStrip_{nullptr};
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_BASEEDITORPAGE_H
