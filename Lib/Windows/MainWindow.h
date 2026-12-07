#ifndef OURPAINT_DESKTOP_UI_MAINWINDOW_H
#define OURPAINT_DESKTOP_UI_MAINWINDOW_H

#include "BaseEditorWindow.h"
#include "DocumentTypes.h"
#include "ToolTypes.h"
#include <QStackedWidget>
#include <QPointer>

class QCloseEvent;

class QLabel;

namespace UI {
    class StartPage;
    class EditorPage;
    class PainterWidget;
    class CommandConsole;
    class SettingsWidget;


    class MainWindow final : public BaseEditorWindow {
        Q_OBJECT

    public:
        explicit MainWindow(QWidget *parent = nullptr);
        ~MainWindow() override = default;

        void initUI() override;
        void setNotificationsEnabled(bool enable);
        void setFilesList(const QVector<ProjectData>& files) const;
        void addTabSlot(const ProjectData& data) const;
        void closeTabSlot(qint64 id) const;
        void deleteTabSlot(qint64 id) const;
        void renameTabSlot(qint64 id, const QString& newName) const;
        void showStartPage();
        void showEditorPage();
        qint64 getActiveTabId() const;
        void setActiveTabId(qint64 id);
        void setActiveTool(ToolsType tool) const;
        void setActiveTool(PrimitiveType tool) const;
        void setActiveTool(ConstraintType tool) const;
        void setHintTool(ToolsType tool) const;
        void setHintTool(PrimitiveType tool) const;
        void setHintTool(ConstraintType tool) const;
        void setHintTools(const QVector<ToolsType>& tools) const;
        void setHintTools(const QVector<PrimitiveType>& tools) const;
        void setHintTools(const QVector<ConstraintType>& tools) const;
        void setHintAllTools() const;
        void clearToolHints() const;
        PainterWidget* getPainterWidget() const;
        CommandConsole* getConsole() const;
        SettingsWidget* getSettingsWidget() const;
        QWidget* getRenderWidget() const;
        QLabel* getStatisticsField() const;

        void closeApplicationSlot();
        bool isStartPageVisible() const;
        bool isEditorPageVisible() const;

        QStackedWidget* getStack() const;
        StartPage* getStartPage() const;
        EditorPage* getEditorPage() const;

    signals:
        void closeApplicationTriggered();
        void createFileFromTabTriggered(const QString& name);
        void createFileFromMenuTriggered();
        void openFileTriggered(const QString& fullPath);
        void activeTabTriggered(qint64 id);
        void closeTabTriggered(qint64 id);
        void deleteTabTriggered(qint64 id);
        void renameTabTriggered(qint64 id, const QString& newName);
        void primitiveToolTriggered(qint64 id, PrimitiveType type);
        void constraintToolTriggered(qint64 id, ConstraintType type);
        void toolTriggered(qint64 id, ToolsType type);

    protected:
        void closeEvent(QCloseEvent *event) override;

    private:
        QStackedWidget *stack_{nullptr};
        StartPage *startPage_{nullptr};
        EditorPage *editorPageWidget_{nullptr};
        QPointer<SettingsWidget> settingsWidget_;
    };
}

#endif
