#ifndef OURPAINT_DESKTOP_UI_UIMANAGER_H
#define OURPAINT_DESKTOP_UI_UIMANAGER_H

#include <QPointer>
#include <QString>

#include "CommandConsole.h"
#include "DocumentTypes.h"
#include "EditorPage.h"
#include "LightEditorWindow.h"
#include "SettingsTypes.h"
#include "ToolTypes.h"

class QWidget;
class QWindow;
class QLineEdit;
class QOpenGLWidget;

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
        explicit UIManager(QObject *parent = nullptr);
        ~UIManager() override;

        void setDOF(int value) const;
        void setDOF(int value, DocumentId id) const;
        void setSettings(const UI::Settings& settings) const;
        bool isActiveStartWindow() const;
        bool isActiveEditorWindow() const;

        void showStartWindow();
        void showLightEditorWindow(const ProjectData& data, QWindow *window);
        void showLightEditorWindow(const ProjectData& data, QOpenGLWidget *window);
        void showEditorWindow(const ProjectData& data, QWindow *window);
        void showEditorWindow(const ProjectData& data, QOpenGLWidget *render);
        void setRenderWindow(QWindow *window, DocumentId id) const;

        void addTabSlot(const ProjectData& data);
        void setStartPageFiles(const QVector<ProjectData>& files);

        void setActiveTab(DocumentId id);
        DocumentId getActiveTabId() const;
        void closeTabSlot(DocumentId id);
        void deleteTabSlot(DocumentId id);
        void renameTabSlot(ProjectData& data) const;

        void addNotification(DocumentId id, const QString& text) const;
        void addNotification(const QString& text) const;
        void setActiveTool(ToolsType t, DocumentId id = -1) const;
        void setActiveTool(PrimitiveType t, DocumentId id = -1) const;
        void setActiveTool(ConstraintType t, DocumentId id = -1) const;
        void setHintConstraintTools(const QVector<ConstraintType>& v,
                                    DocumentId id = -1) const;
        void setHintTool(ToolsType t, DocumentId id = -1) const;
        void setHintTool(PrimitiveType t, DocumentId id = -1) const;
        void setHintTool(ConstraintType t, DocumentId id = -1) const;
        void setHintAllTools(DocumentId id = -1) const;
        void setHintTools(const QVector<ToolsType>& tools, DocumentId id = -1) const;
        void setHintTools(const QVector<PrimitiveType>& tools, DocumentId id = -1) const;
        void setHintTools(const QVector<ConstraintType>& tools, DocumentId id = -1) const;
        void takeOffHintConstraintTools(DocumentId id = -1) const;

    signals:
        void createFileTriggered();
        void createTabTriggered(const QString& name);
        void openFileTriggered(const QString& path);
        void openFileByIDTriggered(DocumentId id);

        void sentCommandTriggered(DocumentId id, const QString command);
        void primitiveTriggered(DocumentId id, PrimitiveType type);
        void constraintTriggered(DocumentId id, ConstraintType type);
        void toolsTriggered(DocumentId id, ToolsType type);

        void activeDocumentTriggered(DocumentId id);
        void closeDocumentRequested(DocumentId id);
        void deleteDocumentRequested(DocumentId id);
        void renameDocumentRequested(DocumentId id, const QString& newName);
        void saveDocumentTriggered(DocumentId id);
        void saveAllDocumentsTriggered();

        void scriptTriggered(const QString& text);
        void settingsChanged(UI::SettingsField field, const UI::Settings& settings);
        void windowClosed();

        void lightEditorRequested(DocumentId id);
        void lightEditorCloseRequested(DocumentId id);
        void lightEditorReturnedToTab(DocumentId id);

    private:
        void ensureMainWindow();
        UI::BaseEditorPage* editorPageFor(DocumentId id) const;
        void connectMainWindowSignals();
        void connectSettingsWidget(const SettingsWidget *widget) const;
        void createLightEditorWindow(const ProjectData& data, QOpenGLWidget *render);
        void createLightEditorWindow(const ProjectData& data, QWindow *window);
        UI::LightEditorWindow* createLightEditorWindowInternal(const ProjectData& data, QWindow *windowRender);
        void connectLightEditorSignals(LightEditorWindow *window, const DocumentId& id);
        void removeLightEditorWindow(DocumentId id);
        void returnTabFromLight(DocumentId id);
        void shutdownFloatingWindows();

        QPointer<MainWindow> mainWindow_;
        bool shuttingDown_{false};
        DocumentRegistry *documents_{nullptr};
        WindowManager *windows_{nullptr};
    };
}
#endif
