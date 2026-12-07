#ifndef OURPAINT_DESKTOP_UI_TABPAGE_H
#define OURPAINT_DESKTOP_UI_TABPAGE_H

#include "BaseEditorPage.h"
#include "DocumentTypes.h"

namespace UI {
    class SideTool;
    class TopBarLightEditor;


    class LightEditorPage final : public BaseEditorPage {
        Q_OBJECT

    public:
        explicit LightEditorPage(QWidget *parent = nullptr, ProjectData projectData = ProjectData{});
        void setName(const QString& name);
        TopBarLightEditor* getTopBar() const;
        ~LightEditorPage() override = default;

    private:
        void initUI() override;

        TopBarLightEditor *topBar_{nullptr};
        SideTool *leftTool_{nullptr};
        SideTool *rightTool_{nullptr};
        ProjectData projectData_;
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_TABPAGE_H
