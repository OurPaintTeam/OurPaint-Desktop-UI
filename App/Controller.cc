#include "Controller.h"
#include "CustomConsole.h"
#include "RenderEngine.h"
#include "../Lib/Core/UIManager.h"
#include "../Lib/Core/ToolTypes.h"
#include <QDebug>
#include "../Lib/PopUp/ConfirmDialog.h"
#include "../Lib/PopUp/PathInputWidget.h"
#include <QDir>
#include <QRandomGenerator>
#include <QSettings>
#include <QWindow>
#include <QLineEdit>
#include <QCursor>
#include <algorithm>
#include <clocale>
#include <QSet>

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
        for (const QChar character : name) {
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
}

namespace AppUI {
Controller::Controller(QObject* parent) : QObject(parent), ui_(new UI::UIManager(this)) {
    setlocale(LC_ALL, "");
    ui_->setRenderWindowFactory([]() -> QWindow* { qDebug() << "[Factory] RenderEngine created"; return new RenderEngine; });
    ui_->setConsoleInputFactory([]() -> QLineEdit* { qDebug() << "[Factory] CustomConsole created"; return new CustomConsole; });
    connectApi();
    loadDemoFiles();
    ui_->setStartPageFiles(demoFiles_);
    ui_->showStartWindow();
    qDebug() << "[Controller] Start window ready; demo files:" << demoFiles_.size();
}
Controller::~Controller() = default;

void Controller::loadDemoFiles() {
    demoFiles_.clear();
    for (int i = 0; i < 7; ++i) {
        UI::ProjectData p;
        p.id = 100 + i;
        p.name = QStringLiteral("Demo_Project_%1").arg(i + 1);
        p.fullPath = QStringLiteral("/demo/OurPaint/%1.ourp").arg(p.name);
        demoFiles_.push_back(p);
        knownNames_.insert(p.name.toCaseFolded());
    }
    struct DemoSettings { double gridStep; double snapStep; int solver; bool showGrid; bool snapping; bool notifications; };
    const DemoSettings settings{QRandomGenerator::global()->bounded(2, 25) / 10.0,
                                QRandomGenerator::global()->bounded(1, 12) / 10.0,
                                QRandomGenerator::global()->bounded(0, 4), true, true, true};
    qDebug() << "[TestSettings] loading generated settings:" << settings.gridStep << settings.snapStep
             << settings.solver << settings.showGrid << settings.snapping << settings.notifications;
    ui_->applyTestSettings(settings.gridStep, settings.snapStep, settings.solver,
                           settings.showGrid, settings.snapping, settings.notifications);
    qDebug() << "[TestSettings] loaded into SettingsWidget; persistence intentionally not enabled";
}

void Controller::connectApi() {
#define LOG0(signal, label) connect(ui_, &UI::UIManager::signal, this, [](){ qDebug() << label; })
    LOG0(saveTriggered, "[UI signal] saveTriggered");
    LOG0(saveAllTriggered, "[UI signal] saveAllTriggered");
    LOG0(settingsChanged, "[UI signal] settingsChanged");
    LOG0(windowClosed, "[UI signal] windowClosed");
#undef LOG0
    connect(ui_, &UI::UIManager::lightEditorRequested, this, [](UI::DocumentId id){ qDebug() << "[UI signal] lightEditorRequested" << id; });
    connect(ui_, &UI::UIManager::createFileTriggered, this, [this](const QString& name){ qDebug() << "[UI signal] createFileTriggered" << name; });
    connect(ui_, &UI::UIManager::openFileTriggered, this, [this](const QString& path){
        qDebug() << "[UI signal] openFileTriggered" << path;
        UI::ProjectData project; project.id = nextId_++; project.fullPath = path; project.name = QFileInfo(path).completeBaseName();
        ui_->showEditorWindow(project);
        ui_->setActiveTool(UI::ToolsType::None);
        ui_->setDOF(4);

        qDebug() << "[Controller] editor opened for" << project.fullPath;
    });
    connect(ui_, &UI::UIManager::openFileByIDTriggered, this, [this](UI::DocumentId id){
        qDebug() << "[UI signal] openFileByIDTriggered" << id;
        for (const auto& project : demoFiles_) {
            if (project.id == id) { ui_->showEditorWindow(project);
                ui_->setActiveTool(UI::ToolsType::None);
                ui_->setDOF(4);
                return; }
        }

    });
    connect(ui_, &UI::UIManager::renameStartPageFileRequested, this, [this](const UI::ProjectData& p){
        const auto name = p.name.trimmed();
        qDebug() << "[UI signal] renameStartPageFileRequested" << p.id << name;
        if (!isValidProjectName(name)) {
            qWarning() << "[Rename] rejected: invalid project name";
            return;
        }
        if (knownNames_.contains(name.toCaseFolded()) &&
            std::none_of(demoFiles_.cbegin(), demoFiles_.cend(), [&p, &name](const UI::ProjectData& item) {
                return item.id == p.id && item.name.compare(name, Qt::CaseInsensitive) == 0;
            })) {
            qWarning() << "[Rename] rejected: name already exists:" << name;
            return;
        }
        for (auto& item : demoFiles_) {
            if (item.id == p.id) {
                knownNames_.remove(item.name.toCaseFolded());
                knownNames_.insert(name.toCaseFolded());
                item.name = name;
                item.fullPath = QStringLiteral("/demo/OurPaint/%1.ourp").arg(name);
                ui_->setStartPageFiles(demoFiles_);
                qDebug() << "[Rename] success:" << p.id << name;
                return;
            }
        }
        qWarning() << "[Rename] rejected: unknown project id" << p.id;
    });
    connect(ui_, &UI::UIManager::deleteStartPageFileRequested, this, [this](const UI::ProjectData& p){ qDebug() << "[UI signal] deleteStartPageFileRequested" << p.id << p.name; for (int i=0;i<demoFiles_.size();++i) { if(demoFiles_[i].id==p.id){knownNames_.remove(demoFiles_[i].name.toCaseFolded()); demoFiles_.removeAt(i);break;} } ui_->setStartPageFiles(demoFiles_); });
    connect(ui_, &UI::UIManager::tabMovedToAnotherWindow, this, [](UI::DocumentId id, quintptr from, quintptr to){ qDebug() << "[UI signal] tabMovedToAnotherWindow" << id << from << to; });
    connect(ui_, &UI::UIManager::sentCommandTriggered, this, [](UI::DocumentId id,const QString& cmd){ qDebug() << "[UI signal] sentCommandTriggered" << id << cmd; });
    connect(ui_, &UI::UIManager::primitiveTriggered, this, [](UI::DocumentId id,UI::PrimitiveType t){ qDebug() << "[UI signal] primitiveTriggered" << id << int(t); });
    connect(ui_, &UI::UIManager::constraintTriggered, this, [](UI::DocumentId id,UI::ConstraintType t){ qDebug() << "[UI signal] constraintTriggered" << id << int(t); });
    connect(ui_, &UI::UIManager::toolsTriggered, this, [](UI::DocumentId id,UI::ToolsType t){ qDebug() << "[UI signal] toolsTriggered" << id << int(t); });
    connect(ui_, &UI::UIManager::activeTabTriggered, this, [](UI::DocumentId id){ qDebug() << "[UI signal] activeTabTriggered" << id; });
    connect(ui_, &UI::UIManager::closeTabRequested, this, [this](UI::DocumentId id){ qDebug() << "[UI signal] closeTabRequested" << id; ui_->closeTabSlot(id); });
    connect(ui_, &UI::UIManager::deleteTabRequested, this, [this](UI::DocumentId id){ qDebug() << "[UI signal] deleteTabRequested" << id; ui_->deleteTabSlot(id); });
    connect(ui_, &UI::UIManager::renameTabRequested, this, [this](UI::DocumentId id,const QString& n){ qDebug() << "[UI signal] renameTabRequested" << id << n; UI::ProjectData data; data.id = id; data.name = n; ui_->renameTabSlot(data); });
    connect(ui_, &UI::UIManager::scriptTriggered, this, [](const QString& path){ const QFileInfo info(path); if (info.exists() && info.isFile() && info.isReadable()) { qDebug() << "[Script] opened:" << info.absoluteFilePath(); } else { qWarning() << "[Script] invalid path:" << path; } });
    connect(ui_, &UI::UIManager::lightEditorCloseRequested, this, [](UI::DocumentId id){ qDebug() << "[UI signal] lightEditorCloseRequested" << id; });
    connect(ui_, &UI::UIManager::lightEditorSaveRequested, this, [](UI::DocumentId id){ qDebug() << "[UI signal] lightEditorSaveRequested" << id; });
    connect(ui_, &UI::UIManager::lightEditorSaveAllRequested, this, [](UI::DocumentId id){ qDebug() << "[UI signal] lightEditorSaveAllRequested" << id; });
    connect(ui_, &UI::UIManager::lightEditorHighlightStateRequested, this, [](UI::DocumentId id,bool b){ qDebug() << "[UI signal] lightEditorHighlightStateRequested" << id << b; });
    connect(ui_, &UI::UIManager::saveTriggered, this, &Controller::showSaveQuestion);
    connect(ui_, &UI::UIManager::saveAllTriggered, this, &Controller::showSaveQuestion);
    connect(ui_, &UI::UIManager::lightEditorSaveRequested, this, [this](UI::DocumentId id){ qDebug() << "[SaveDialog] floating document" << id; showSaveQuestion(); });
    connect(ui_, &UI::UIManager::lightEditorSaveAllRequested, this, [this](UI::DocumentId id){ qDebug() << "[SaveDialog] floating save all" << id; showSaveQuestion(); });
    connect(ui_, &UI::UIManager::createFileTriggered, this, [this](const QString& requestedName){
        QString name = requestedName.trimmed();
        if (name.isEmpty()) { name = QStringLiteral("Untitled_%1").arg(QRandomGenerator::global()->generate()); }
        if (!isValidProjectName(name)) {
            qWarning() << "[Create] rejected: invalid project name";
            return;
        }
        if (knownNames_.contains(name.toCaseFolded())) {
            qWarning() << "[Create] rejected: name already exists:" << name;
            return;
        }
        UI::ProjectData project;
        project.id = nextId_++;
        project.name = name;
        project.fullPath = QDir::homePath() + QStringLiteral("/%1.ourp").arg(name);
        knownNames_.insert(name.toCaseFolded());
        if (!requestedName.trimmed().isEmpty()) {
            qDebug() << "[Create tab] success:" << name << "id:" << project.id;
            ui_->addTabSlot(project);
        } else {
            qDebug() << "[Create file] success:" << name << "id:" << project.id;
            ui_->showEditorWindow(project);
        }
    });
}

void Controller::showSaveQuestion() {
    auto* question = new UI::ConfirmDialog(tr("Do you want to save changes before continuing?"),
                                           tr("Yes"), tr("No"));
    question->setAttribute(Qt::WA_DeleteOnClose);
    connect(question, &UI::ConfirmDialog::yesClicked, this, [this]() {
        auto* pathDialog = new UI::PathInputWidget(tr("Enter the full path to save the project:"), nullptr, UI::PathMode::SaveOurp);
        pathDialog->setAttribute(Qt::WA_DeleteOnClose);
        pathDialog->setWindowTitle(tr("Save project"));
        connect(pathDialog, &UI::InputWidget::inputEnteredTriggered, this, [](const QString& path) {
            const QString cleanPath = QDir::cleanPath(path.trimmed());
            if (cleanPath.isEmpty()) { qWarning() << "[Save] cancelled: empty path"; return; }
            qDebug() << "[Save] destination selected:" << cleanPath;
            qWarning() << "[Save] project serialization is not connected in this project build; no file was written";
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
    for (const QString& path : paths) {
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
