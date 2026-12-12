#ifndef OURPAINT_APP_CONTROLLER_H
#define OURPAINT_APP_CONTROLLER_H

#include <QObject>
#include <QMap>
#include <QVector>
#include "../Lib/Core/DocumentTypes.h"
#include "Primitives.h"
#include "RenderWidget.h" // Для RenderWidget::Tool

namespace UI { class UIManager; }

namespace AppUI {
    class Render;

    struct SessionMain {
        QVector<UI::DocumentId> docIds;
        RenderWidget* widget{nullptr};
    };

    struct SessionLight {
        UI::DocumentId docId{-1};
        RenderWidget* widget{nullptr};
    };

    class Controller final : public QObject {
        Q_OBJECT
    public:
        explicit Controller(QObject* parent = nullptr);
        ~Controller() override;

        UI::UIManager* ui() const { return ui_; }

    private:
        void initProjects();
        void connectApi();
        void connectWidgetSignals(RenderWidget* widget);

        void openInMain(UI::DocumentId id);
        void openInLight(UI::DocumentId id);
        void moveMainToLight(UI::DocumentId id);
        void moveLightToMain(UI::DocumentId id);
        void forgetDocument(UI::DocumentId id);
        void setActiveTab(UI::DocumentId id);
        UI::DocumentId createProject(const QString& requestedName, bool asTab);

    
        void setActiveTool(RenderWidget::Tool tool);

        UI::UIManager* ui_{nullptr};
        QMap<UI::DocumentId, UI::ProjectData> projects_;
        QMap<UI::DocumentId, QVector<Primitive>> documentPrimitives_;

        SessionMain mainSession_;
        QVector<SessionLight> lightSessions_;

        UI::DocumentId nextId_{11};
        RenderWidget::Tool activeTool_{RenderWidget::Tool::Line};
    };
}
#endif