#ifndef OURPAINT_DESKTOP_UI_TABWINDOW_H
#define OURPAINT_DESKTOP_UI_TABWINDOW_H

#include <QString>

#include "BaseEditorWindow.h"
#include "DocumentTypes.h"

class QCloseEvent;

namespace UI {
    class LightEditorPage;
    class BaseEditorPage;
    class SettingsWidget;


    class LightEditorWindow : public BaseEditorWindow {
        Q_OBJECT

    public:
        explicit LightEditorWindow(const ProjectData& data, QWidget *parent = nullptr);
        ~LightEditorWindow() override = default;

        void initUI() override;
        void setNotificationsEnabled(bool enable);
        qint64 id() const;
        BaseEditorPage* getEditorPage() const;
        void setActiveTool(ToolsType tool) const;
        void setActiveTool(PrimitiveType tool) const;
        void setActiveTool(ConstraintType tool) const;
        void setHintConstraintTools(const QVector<ConstraintType>& vecTools) const;
        void takeOffHintConstraintTools() const;
        void setName(const QString& name);
        void setSettingsWidget(SettingsWidget *widget) const;
        const ProjectData& projectData() const;
        void requestHighlights(bool enabled);
    signals:
        void closeRequested(qint64 id);
        void saveRequested(qint64 id);
        void highlightStateRequested(qint64 id, bool enabled);
        void windowClosed();

    protected:
        void closeEvent(QCloseEvent *event) override;

    private:
        ProjectData projectData_;
        LightEditorPage *lightEditorPage_{nullptr};
    };
} // namespace UI

#endif // OURPAINT_DESKTOP_UI_TABWINDOW_H
