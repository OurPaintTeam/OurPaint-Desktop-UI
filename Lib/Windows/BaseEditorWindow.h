#ifndef OURPAINT_DESKTOP_UI_BASEEDITORWINDOW_H
#define OURPAINT_DESKTOP_UI_BASEEDITORWINDOW_H

#include <QString>

#include "BaseWindow.h"

class QLineEdit;
class QOpenGLWindow;
class QWindow;

namespace UI {
    enum class ConstraintType;
    enum class PrimitiveType;
    enum class ToolsType;
    class BaseEditorPage;


    class BaseEditorWindow : public BaseWindow {
        Q_OBJECT

    public:
        explicit BaseEditorWindow(QWidget *parent = nullptr);
        ~BaseEditorWindow() override = default;

        void setActiveTool(ToolsType tool);
        void setActiveTool(PrimitiveType tool);
        void setActiveTool(ConstraintType tool);
        void setHintConstraintTools(const QVector<ConstraintType>& vecTools);
        void takeOffHint();

        void setActiveID(const qint64& id);

        void setQOpenGLPainter(QOpenGLWindow *engine) const;
        void setQWindowRender(QWindow *engine) const;
        void setCommandConsoleEngine(QLineEdit *engine) const;


    protected:
        void initEditor(BaseEditorPage *editorPage);

        BaseEditorPage *editorPage_{nullptr};
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_BASEEDITORWINDOW_H
