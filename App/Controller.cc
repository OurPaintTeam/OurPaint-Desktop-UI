#include "Controller.h"
#include "Render.h"
#include "../Lib/Core/UIManager.h"
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <algorithm>

namespace AppUI {

    Controller::Controller(QObject *parent)
        : QObject(parent), ui_(new UI::UIManager(this)) {
        initProjects();
        connectApi();

        QVector<UI::ProjectData> all;
        all.reserve(projects_.size());
        for (const auto& p: projects_) all.push_back(p);
        ui_->setStartPageFiles(all);
        ui_->showStartWindow();
    }

    Controller::~Controller() = default;

    void Controller::initProjects() {
        projects_.clear();
        for (int i = 1; i <= 10; ++i) {
            UI::ProjectData p;
            p.id = i;
            p.name = QStringLiteral("Project%1").arg(i);
            p.fullPath = QDir::homePath() + QStringLiteral("/%1.ourp").arg(p.name);
            projects_.insert(p.id, p);
        }
        nextId_ = 11;
    }

    void Controller::connectWidgetSignals(RenderWidget* widget) {
        connect(widget, &RenderWidget::primitiveAdded, this,
            [this, widget](UI::DocumentId id, const Primitive& prim) {
                documentPrimitives_[id].push_back(prim);
                widget->setPrimitives(documentPrimitives_[id]);
            });
    }

    void Controller::setActiveTool(RenderWidget::Tool tool) {
        activeTool_ = tool;
        if (mainSession_.widget) {
            mainSession_.widget->setTool(tool);
        }
        for (auto& s : lightSessions_) {
            if (s.widget) {
                s.widget->setTool(tool);
            }
        }
    }

    void Controller::openInMain(UI::DocumentId id) {
        if (!projects_.contains(id)) { return; }

        if (!mainSession_.widget) {
            mainSession_.widget = new AppUI::RenderWidget();
            mainSession_.widget->setTool(activeTool_);
            connectWidgetSignals(mainSession_.widget);
            ui_->showEditorWindow(projects_.value(id), mainSession_.widget);
        } else {
            ui_->addTabSlot(projects_.value(id));
        }



        if (!mainSession_.docIds.contains(id)) {
            mainSession_.docIds.push_back(id);
        }

        setActiveTab(id);

        qDebug() << "[Main] opened id:" << id;
    }

    void Controller::openInLight(UI::DocumentId id) {
        if (!projects_.contains(id)) { return; }

        for (const auto& s: std::as_const(lightSessions_)) {
            if (s.docId == id) {
                qDebug() << "[Light] already open, id:" << id;
                return;
            }
        }

        auto *renderWidget = new AppUI::RenderWidget();
        renderWidget->setTool(activeTool_);
        connectWidgetSignals(renderWidget);

        ui_->showLightEditorWindow(projects_.value(id), renderWidget);

        renderWidget->setActiveDocument(id);
        renderWidget->setPrimitives(documentPrimitives_.value(id));

        lightSessions_.push_back({id, renderWidget});
        qDebug() << "[Light] opened, id:" << id;
    }

    void Controller::moveMainToLight(UI::DocumentId id) {
        mainSession_.docIds.removeAll(id);
        openInLight(id);
    }

    void Controller::moveLightToMain(UI::DocumentId id) {
        for (int i = 0; i < lightSessions_.size(); ++i) {
            if (lightSessions_[i].docId == id) {
                lightSessions_.removeAt(i);
                break;
            }
        }
        openInMain(id);
    }

    void Controller::forgetDocument(UI::DocumentId id) {
        mainSession_.docIds.removeAll(id);
        for (int i = lightSessions_.size() - 1; i >= 0; --i) {
            if (lightSessions_[i].docId == id) {
                lightSessions_.removeAt(i);
            }
        }
        documentPrimitives_.remove(id);
    }

    void Controller::setActiveTab(UI::DocumentId id) {
        if (mainSession_.docIds.contains(id) && mainSession_.widget) {
            mainSession_.widget->setActiveDocument(id);
            mainSession_.widget->setPrimitives(documentPrimitives_.value(id));
        } else {
            for (auto& s : lightSessions_) {
                if (s.docId == id && s.widget) {
                    s.widget->setActiveDocument(id);
                    s.widget->setPrimitives(documentPrimitives_.value(id));
                }
            }
        }
    }

    UI::DocumentId Controller::createProject(const QString& requestedName, bool asTab) {
        QString name = requestedName.trimmed();
        if (name.isEmpty()) {
            name = QStringLiteral("Project%1").arg(nextId_);
        }

        UI::ProjectData p;
        p.id = nextId_++;
        p.name = name;
        p.fullPath = QDir::homePath() + QStringLiteral("/%1.ourp").arg(p.name);
        projects_.insert(p.id, p);

        if (asTab) {
            openInMain(p.id);
        } else {
            openInLight(p.id);
        }
        return p.id;
    }

    void Controller::connectApi() {

        connect(ui_, &UI::UIManager::openFileByIDTriggered, this, &Controller::openInMain);
        connect(ui_, &UI::UIManager::activeDocumentTriggered, this, &Controller::setActiveTab);
        connect(ui_, &UI::UIManager::createTabTriggered, this, [this](const QString& name) {
            createProject(name, true);
        });

        connect(ui_, &UI::UIManager::createFileTriggered, this, [this]() {
            createProject("ddd", true);
        });

        connect(ui_, &UI::UIManager::openFileTriggered, this, [this](const QString& path) {
            QFileInfo info(path);
            UI::ProjectData p;
            p.id = nextId_++;
            p.name = info.completeBaseName();
            p.fullPath = path;
            projects_.insert(p.id, p);
            openInMain(p.id);
        });

        connect(ui_, &UI::UIManager::closeDocumentRequested, this, &Controller::forgetDocument);
        connect(ui_, &UI::UIManager::deleteDocumentRequested, this, &Controller::forgetDocument);

        connect(ui_, &UI::UIManager::lightEditorRequested, this, &Controller::moveMainToLight);
        connect(ui_, &UI::UIManager::lightEditorReturnedToTab, this, &Controller::moveLightToMain);

        connect(ui_, &UI::UIManager::primitiveTriggered, this, [this](UI::DocumentId, UI::PrimitiveType t) {
            switch (t) {
                case UI::PrimitiveType::Point: setActiveTool(RenderWidget::Tool::Point); break;
                case UI::PrimitiveType::Line: setActiveTool(RenderWidget::Tool::Line); break;
                case UI::PrimitiveType::CircleByRadius: setActiveTool(RenderWidget::Tool::Circle); break;
                case UI::PrimitiveType::ArcThreePoints:
                case UI::PrimitiveType::ArcByRadius:
                case UI::PrimitiveType::ArcByDiameter: setActiveTool(RenderWidget::Tool::Arc); break;
                default: break;
            }
        });
    }
}