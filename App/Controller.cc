#include "Controller.h"
#include "RenderEngine.h"
#include "../Lib/Core/UIManager.h"
#include "../Lib/Core/ToolTypes.h"
#include <QDebug>
#include "../Lib/PopUp/ConfirmDialog.h"
#include "../Lib/PopUp/PathInputWidget.h"
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QWindow>
#include <QLineEdit>
#include <QCursor>
#include <algorithm>
#include <clocale>
#include <QSet>

#include "SettingsTypes.h"

namespace {
    constexpr int kMaxProjectNameLength = 128;
    constexpr int kMaxCommandLinePaths = 64;
    constexpr qsizetype kMaxProjectPathLength = 32768;


    bool isValidProjectName(const QString& name) {
        if (name.isEmpty() || name.size() > kMaxProjectNameLength ||
            name == QStringLiteral(".") || name == QStringLiteral("..") ||
            name.endsWith(QLatin1Char('.')) || name.endsWith(QLatin1Char(' ')) ||
            name.contains(QLatin1Char('/')) || name.contains(QLatin1Char('\\'))) {
            return false;
        }

        static const QString invalidCharacters = QStringLiteral("<>:\"|?*");
        for (const QChar character: name) {
            if (character.isNull() || !character.isPrint() || invalidCharacters.contains(character)) {
                return false;
            }
        }

        const QString deviceName = name.section(QLatin1Char('.'), 0, 0).toUpper();
        static const QSet<QString> reservedNames = {
            QStringLiteral("CON"), QStringLiteral("PRN"), QStringLiteral("AUX"),
            QStringLiteral("NUL"), QStringLiteral("COM1"), QStringLiteral("COM2"),
            QStringLiteral("COM3"), QStringLiteral("COM4"), QStringLiteral("COM5"),
            QStringLiteral("COM6"), QStringLiteral("COM7"), QStringLiteral("COM8"),
            QStringLiteral("COM9"), QStringLiteral("LPT1"), QStringLiteral("LPT2"),
            QStringLiteral("LPT3"), QStringLiteral("LPT4"), QStringLiteral("LPT5"),
            QStringLiteral("LPT6"), QStringLiteral("LPT7"), QStringLiteral("LPT8"),
            QStringLiteral("LPT9")
        };
        return !reservedNames.contains(deviceName);
    }


    QString defaultProjectPath(const QString& name) {
        return QDir::homePath() + QStringLiteral("/%1.ourp").arg(name);
    }
}

namespace AppUI {
    Controller::Controller(QObject *parent)
        : QObject(parent), ui_(new UI::UIManager(this)) {
        setlocale(LC_ALL, "");
        connectApi();
        initProjects();
        loadSettings();
        ui_->setStartPageFiles(allProjects());
        ui_->showStartWindow();
        qDebug() << "[Controller] Start window ready; projects:" << projects_.size();
    }


    Controller::~Controller() = default;


    void Controller::initProjects() {
        projects_.clear();

        for (int i = 0; i < 10; ++i) {
            UI::ProjectData p;
            p.id =  i;
            p.name = QStringLiteral("Project%1").arg(i + 1); // Project1 .. Project10
            p.fullPath = defaultProjectPath(p.name);
            projects_.insert(p.id, p);
        }

        nextId_ = 1;
        nextProjectNumber_ = 11;
        qDebug() << "[Controller] preloaded projects:" << projects_.size();
    }


    QString Controller::ensureUniqueName(const QString& requested) const {
        QSet<QString> existing;
        for (const auto& p: projects_) existing.insert(p.name.toCaseFolded());

        if (!requested.isEmpty() && !existing.contains(requested.toCaseFolded())) {
            return requested;
        }

        int n = nextProjectNumber_;
        QString candidate;
        do {
            candidate = QStringLiteral("Project%1").arg(n++);
        } while (existing.contains(candidate.toCaseFolded()));
        return candidate;
    }


    UI::DocumentId Controller::createProject(const QString& requestedName, const bool asTab) {
        QString name = requestedName.trimmed();

        if (name.isEmpty()) {
            name = ensureUniqueName(QString()); // Project11, Project12, …
        } else {
            if (!isValidProjectName(name)) {
                qWarning() << "[Create] rejected: invalid project name";
                return -1;
            }
            for (const auto& p: projects_) {
                if (p.name.compare(name, Qt::CaseInsensitive) == 0) {
                    qWarning() << "[Create] rejected: name already exists:" << name;
                    return -1;
                }
            }
        }

        UI::ProjectData project;
        project.id = nextId_++; // 1, 2, 3 …
        project.name = name;
        project.fullPath = defaultProjectPath(name);
        projects_.insert(project.id, project);

        if (name.startsWith(QStringLiteral("Project"))) {
            bool ok = false;
            const int n = name.mid(7).toInt(&ok);
            if (ok && n >= nextProjectNumber_) nextProjectNumber_ = n + 1;
        }

        if (asTab) {
            qDebug() << "[Create tab] success:" << name << "id:" << project.id;
            ui_->addTabSlot(project);
        } else {
            qDebug() << "[Create file] success:" << name << "id:" << project.id;
            ui_->showEditorWindow(project, new RenderEngine());
        }
        return project.id;
    }


    UI::ProjectData Controller::projectData(const UI::DocumentId id) const {
        return projects_.value(id);
    }


    QVector<UI::ProjectData> Controller::allProjects() const {
        QVector<UI::ProjectData> out;
        out.reserve(projects_.size());
        for (const auto& p: projects_) out.push_back(p);
        return out;
    }


    void Controller::loadSettings() {
        UI::Settings s;
        s.snap.gridStep = 1.0;
        s.snap.snapStep = 1.0;
        s.general.solver = UI::SolverType::DOGLEG;
        s.snap.gridEnabled = true;
        s.snap.snapEnabled = true;
        s.general.notificationsEnabled = true;
        ui_->setSettings(s);
    }


    void Controller::connectApi() {
#define LOG0(signal, label) connect(ui_, &UI::UIManager::signal, this, [](){ qDebug() << label; })
        LOG0(saveDocumentTriggered, "[UI signal] saveTriggered");
        LOG0(saveAllDocumentsTriggered, "[UI signal] saveAllTriggered");
        LOG0(settingsChanged, "[UI signal] settingsChanged");
        LOG0(windowClosed, "[UI signal] windowClosed");
#undef LOG0

        connect(ui_, &UI::UIManager::lightEditorRequested, this, [this](UI::DocumentId id) {
            qDebug() << "[UI signal] lightEditorRequested" << id;
            if (!projects_.contains(id)) {
                qWarning() << "[Light] unknown id" << id;
                return;
            }
            ui_->showLightEditorWindow(projects_.value(id), new RenderEngine());
        });

        connect(ui_, &UI::UIManager::openFileTriggered, this, [this](const QString& path) {
            qDebug() << "[UI signal] openFileTriggered" << path;

            UI::ProjectData project;
            project.id = nextId_++;
            project.fullPath = path;
            project.name = ensureUniqueName(QFileInfo(path).completeBaseName());
            projects_.insert(project.id, project);

            ui_->showEditorWindow(project, new RenderEngine());
            ui_->setActiveTool(UI::ToolsType::None);
            ui_->setDOF(4);
            qDebug() << "[Controller] editor opened for" << project.fullPath
                    << "as" << project.name << "id:" << project.id;
        });

        connect(ui_, &UI::UIManager::openFileByIDTriggered, this, [this](UI::DocumentId id) {
            qDebug() << "[UI signal] openFileByIDTriggered" << id;
            if (!projects_.contains(id)) {
                qWarning() << "[Open by id] unknown project id" << id;
                return;
            }
            ui_->showEditorWindow(projects_.value(id), new RenderEngine());
            ui_->setActiveTool(UI::ToolsType::None);
            ui_->setDOF(4);
        });
        connect(ui_, &UI::UIManager::deleteDocumentRequested, this, [this](UI::DocumentId id) {
            const bool fromStart = ui_->isActiveStartWindow();
            qDebug() << "[UI signal] deleteDocumentRequested" << id
                    << "context:" << (fromStart ? "start" : "editor");

            if (!projects_.contains(id)) {
                qWarning() << "[Delete] unknown project id" << id;
                return;
            }

            projects_.remove(id);

            ui_->deleteTabSlot(id);

            ui_->setStartPageFiles(allProjects());

            if (!fromStart && ui_->getActiveTabId() < 0) {
                ui_->showStartWindow();
            }
        });
        connect(ui_, &UI::UIManager::renameDocumentRequested, this,
                [this](UI::DocumentId id, const QString& n) {
                    const QString name = n.trimmed();
                    const bool fromStart = ui_->isActiveStartWindow();
                    qDebug() << "[UI signal] renameDocumentRequested" << id << name
                            << "context:" << (fromStart ? "start" : "editor");

                    if (!isValidProjectName(name)) {
                        qWarning() << "[Rename] rejected: invalid project name";
                        return;
                    }
                    if (!projects_.contains(id)) {
                        qWarning() << "[Rename] rejected: unknown project id" << id;
                        return;
                    }
                    for (const auto& other: projects_) {
                        if (other.id != id &&
                            other.name.compare(name, Qt::CaseInsensitive) == 0) {
                            qWarning() << "[Rename] rejected: name already exists:" << name;
                            return;
                        }
                    }

                    UI::ProjectData& target = projects_[id];
                    target.name = name;
                    target.fullPath = defaultProjectPath(name);

                    if (name.startsWith(QStringLiteral("Project"))) {
                        bool ok = false;
                        const int num = name.mid(7).toInt(&ok);
                        if (ok && num >= nextProjectNumber_) nextProjectNumber_ = num + 1;
                    }

                    ui_->setStartPageFiles(allProjects());

                    ui_->renameTabSlot(projects_[id]);

                    qDebug() << "[Rename] success:" << id << name
                            << "from" << (fromStart ? "start" : "editor");
                });
        connect(ui_, &UI::UIManager::createFileTriggered, this,
                [this](const QString& requestedName) {
                    const bool asTab = !requestedName.trimmed().isEmpty();
                    createProject(requestedName, asTab);
                });
        connect(ui_, &UI::UIManager::sentCommandTriggered, this, [](UI::DocumentId id, const QString& cmd) {
            qDebug() << "[UI signal] sentCommandTriggered" << id << cmd;
        });
        connect(ui_, &UI::UIManager::primitiveTriggered, this, [](UI::DocumentId id, UI::PrimitiveType t) {
            qDebug() << "[UI signal] primitiveTriggered" << id << int(t);
        });
        connect(ui_, &UI::UIManager::constraintTriggered, this, [](UI::DocumentId id, UI::ConstraintType t) {
            qDebug() << "[UI signal] constraintTriggered" << id << int(t);
        });
        connect(ui_, &UI::UIManager::toolsTriggered, this, [](UI::DocumentId id, UI::ToolsType t) {
            qDebug() << "[UI signal] toolsTriggered" << id << int(t);
        });
        connect(ui_, &UI::UIManager::activeDocumentTriggered, this, [](UI::DocumentId id) {
            qDebug() << "[UI signal] activeTabTriggered" << id;
        });
        connect(ui_, &UI::UIManager::closeDocumentRequested, this, [this](UI::DocumentId id) {
            qDebug() << "[UI signal] closeTabRequested" << id;
            ui_->closeTabSlot(id);
        });
        connect(ui_, &UI::UIManager::scriptTriggered, this, [](const QString& path) {
            const QFileInfo info(path);
            if (info.exists() && info.isFile() && info.isReadable()) {
                qDebug() << "[Script] opened:" << info.absoluteFilePath();
            } else {
                qWarning() << "[Script] invalid path:" << path;
            }
        });
        connect(ui_, &UI::UIManager::lightEditorCloseRequested, this, [](UI::DocumentId id) {
            qDebug() << "[UI signal] lightEditorCloseRequested" << id;
        });
        connect(ui_, &UI::UIManager::saveDocumentTriggered, this, &Controller::showSaveQuestion);
        connect(ui_, &UI::UIManager::saveAllDocumentsTriggered, this, &Controller::showSaveQuestion);
    }


    void Controller::showSaveQuestion() {
        auto *question = new UI::ConfirmDialog(tr("Do you want to save changes before continuing?"),
                                               tr("Yes"), tr("No"));
        question->setAttribute(Qt::WA_DeleteOnClose);
        connect(question, &UI::ConfirmDialog::yesClicked, this, [this]() {
            auto *pathDialog = new UI::PathInputWidget(tr("Enter the full path to save the project:"), nullptr,
                                                       UI::PathMode::SaveOurp);
            pathDialog->setAttribute(Qt::WA_DeleteOnClose);
            pathDialog->setWindowTitle(tr("Save project"));
            connect(pathDialog, &UI::InputWidget::inputEnteredTriggered, this, [](const QString& path) {
                const QString cleanPath = QDir::cleanPath(path.trimmed());
                if (cleanPath.isEmpty()) {
                    qWarning() << "[Save] cancelled: empty path";
                    return;
                }
                qDebug() << "[Save] destination selected:" << cleanPath;
                qWarning() <<
                        "[Save] project serialization is not connected in this project build; no file was written";
            });
            pathDialog->move(QCursor::pos());
            pathDialog->show();
            qDebug() << "[Save] user chose Yes; waiting for destination";
        });
        connect(question, &UI::ConfirmDialog::noClicked, this, []() { qDebug() << "[Save] user chose No"; });
        connect(question, &UI::ConfirmDialog::cancelClicked, this, []() { qDebug() << "[Save] user cancelled"; });
        question->move(QCursor::pos());
        question->show();
    }


    void Controller::openFilesFromCommandLine(const QStringList& paths) {
        if (paths.size() > kMaxCommandLinePaths) {
            qWarning() << "[Controller] rejected too many project paths";
            return;
        }

        QSet<QString> openedPaths;
        for (const QString& path: paths) {
            if (path.trimmed().isEmpty() || path.size() > kMaxProjectPathLength) {
                qWarning() << "[Controller] rejected invalid project path";
                continue;
            }

            const QFileInfo info(path);
            if (info.suffix().compare(QStringLiteral("ourp"), Qt::CaseInsensitive) != 0 ||
                !info.exists() || !info.isFile() || !info.isReadable()) {
                qWarning() << "[Controller] rejected project path:" << path;
                continue;
            }

            const QString canonicalPath = info.canonicalFilePath();
            if (canonicalPath.isEmpty() || openedPaths.contains(canonicalPath)) {
                continue;
            }

            openedPaths.insert(canonicalPath);
            ui_->requestOpenFilePath(canonicalPath);
        }
    }
}
