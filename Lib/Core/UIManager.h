#ifndef OURPAINT_DESKTOP_UI_UIMANAGER_H
#define OURPAINT_DESKTOP_UI_UIMANAGER_H

#include <QObject>
#include <QVector>
#include <QString>
#include <QPointer>
#include <functional>

#include "CommandConsole.h"
#include "ToolTypes.h"
#include "DocumentTypes.h"

class QWidget;
class QWindow;
class QLineEdit;

namespace UI {
    class PainterWidget;
    class MainWindow;
class DocumentRegistry;
class WindowManager;
class BaseEditorPage;
class SettingsWidget;

class UIManager final : public QObject {
    Q_OBJECT
public:
    explicit UIManager(QObject* parent = nullptr);
    ~UIManager() override;

    CommandConsole* commandConsoleMainWindow() const;
    CommandConsole* commandConsoleLightWindow(const DocumentId& id) const;
    PainterWidget* paintWidgetMainWindow() const;
    PainterWidget* paintWidgetLightWindow(const DocumentId& id) const;
    SettingsWidget* settingsWidget() const;

    void setDOF(int value) const;
    void setDOF(int value,DocumentId id) const;

    void showStartWindow();

    // Factories let the host application provide renderer/console implementations
    // without depending on internal widgets. Ownership transfers to the UI layer.
    void setRenderWindowFactory(std::function<QWindow*()> factory);
    void setConsoleInputFactory(std::function<QLineEdit*()> factory);
    void addTabSlot(const ProjectData& data);
    void showEditorWindow(const ProjectData& data);
    void showLightEditorWindow(const ProjectData& data);
    void requestLightEditorHighlights(DocumentId id, bool enabled);
    void requestOpenFilePath(const QString& path);
    void requestCreateFile(const QString& name);
    void setStartPageFiles(const QVector<ProjectData>& files);
    
    void setActiveTab(DocumentId id);
    DocumentId getActiveTabId() const;
    void closeTabSlot(DocumentId id);
    void deleteTabSlot(DocumentId id);
    void renameTabSlot(ProjectData& data);

    void addNotification(DocumentId id, const QString& text) const;
    void addNotification(const QString& text) const;
    void setActiveTool(ToolsType tool) const;
    void setActiveTool(PrimitiveType tool) const;
    void setActiveTool(ConstraintType tool) const;
    void setHintConstraintTools(const QVector<ConstraintType>& vecTools) const;
    void setHintTool(ToolsType tool) const;
    void setHintTool(PrimitiveType tool) const;
    void setHintTool(ConstraintType tool) const;
    void setHintTools(const QVector<ToolsType>& tools) const;
    void setHintTools(const QVector<PrimitiveType>& tools) const;
    void setHintTools(const QVector<ConstraintType>& tools) const;
    void setHintAllTools() const;
    void takeOffHintConstraintTools() const;

signals:
    void createFileTriggered(const QString& path);
    void openFileTriggered(const QString& path);
    void openFileByIDTriggered(DocumentId id);
    void renameStartPageFileRequested(const ProjectData& data);
    void deleteStartPageFileRequested(const ProjectData& data);
    void tabMovedToAnotherWindow(DocumentId fileId, quintptr sourceWindowPtr, quintptr targetWindowPtr);
    void sentCommandTriggered(DocumentId id, const QString command);
    void primitiveTriggered(DocumentId id, PrimitiveType type);
    void constraintTriggered(DocumentId id, ConstraintType type);
    void toolsTriggered(DocumentId id, ToolsType type);
    void activeTabTriggered(DocumentId id);
    void closeTabRequested(DocumentId id);
    void deleteTabRequested(DocumentId id);
    void renameTabRequested(DocumentId id, const QString& newName);
    void scriptTriggered(const QString& text);
    void settingsChanged();
    void saveTriggered();
    void saveAllTriggered();
    void windowClosed();
    void lightEditorRequested(DocumentId id);
    void lightEditorCloseRequested(DocumentId id);
    void lightEditorSaveRequested(DocumentId id);
    void lightEditorSaveAllRequested(DocumentId id);
    void lightEditorHighlightStateRequested(DocumentId id, bool enabled);

private:
    void ensureMainWindow();
    void installEditorIntegrations(BaseEditorPage* page);
    void installRenderIntegration(BaseEditorPage* page);
    void installConsoleIntegration(BaseEditorPage* page);
    void connectMainWindowSignals();
    void connectSettingsWidget(const SettingsWidget* widget) const;
    void createLightEditorWindow(const ProjectData& data);
    void removeLightEditorWindow(DocumentId id);
    void returnTabFromLight(DocumentId id);
    void shutdownFloatingWindows();

    QPointer<MainWindow> mainWindow_;
    bool shuttingDown_{false};
    DocumentRegistry* documents_{nullptr};
    WindowManager* windows_{nullptr};
    std::function<QWindow*()> renderWindowFactory_;
    std::function<QLineEdit*()> consoleInputFactory_;
};
}
#endif
