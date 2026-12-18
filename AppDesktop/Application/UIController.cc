#include "UIController.h"

#include "Widgets/Panels/FileAssociationPanel.h"

#include <Actions/ActionCatalog.h>
#include <Appearance/AppTheme.h>
#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>
#include <Documents/DocumentPaths.h>
#include <Localization/TranslationManager.h>

#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QStringList>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace {
    constexpr int MAX_DOCUMENT_NAME_LENGTH = 200;
    constexpr int UNTITLED_UUID_PREFIX_LENGTH = 8;
    constexpr qint32 MIN_INITIAL_DOF = 1;
    constexpr qint32 MAX_INITIAL_DOF_EXCLUSIVE = 101;
    constexpr qsizetype FIRST_APPLICATION_ARGUMENT_INDEX = 1;
    constexpr qsizetype MAX_RECENT_FILES = 10;
    constexpr quint64 FIRST_DUPLICATE_NAME_SUFFIX = 2;

    quint64 randomDofValue() {
        return static_cast<quint64>(QRandomGenerator::global()->bounded(
            MIN_INITIAL_DOF, MAX_INITIAL_DOF_EXCLUSIVE));
    }

    QString exportExtension(const UI::ActionId action) {
        switch (action) {
        case UI::ActionId::ExportPng:
            return QStringLiteral("png");
        case UI::ActionId::ExportJpg:
            return QStringLiteral("jpg");
        case UI::ActionId::ExportPdf:
            return QStringLiteral("pdf");
        case UI::ActionId::ExportSvg:
            return QStringLiteral("svg");
        case UI::ActionId::ExportOurPaint:
            return QStringLiteral("ourp");
        default:
            return {};
        }
    }
}

AppUI::UIController::UIController()
    : QObject(nullptr), uiManager_(), notificationManager_(uiManager_) {
    UI::assignObjectName(*this, QStringLiteral("app.controller.ui"));
    QObject::connect(&uiManager_, &UI::UIManager::actionRequested,
                     this, &UIController::handleActionRequest);
    QObject::connect(&uiManager_, &UI::UIManager::startPageShown, &uiManager_, [this]() {
        uiManager_.setStartPageDocuments(startPageDocumentInfos());
        uiManager_.setRecentFiles(recentFilePaths_);
    });
    connect(&uiManager_, &UI::UIManager::recentFilesHovered, this, [this]() {
        uiManager_.setRecentFiles(recentFilePaths_);
    });
    QObject::connect(&uiManager_, &UI::UIManager::activeDocumentChanged, this,
                     &UIController::handleMainActiveDocumentChanged);
    connect(&uiManager_, &UI::UIManager::savePathSelected,
            this, &UIController::handleSavePathSelected);
    connect(&uiManager_, &UI::UIManager::unsavedChangesChoice,
            this, &UIController::handleUnsavedChangesChoice);
    connect(&uiManager_, &UI::UIManager::applicationCloseRequested,
            this, &UIController::handleApplicationCloseRequested);
    connect(&uiManager_, &UI::UIManager::lightEditorCloseRequested,
            this, &UIController::handleLightEditorCloseRequested);
    connect(&uiManager_, &UI::UIManager::parameterAccepted, this,
            [this](const UI::DocumentID id, const UI::ConstraintType constraint, const double value) {
                if (isOpen(id) && UI::isValidSketchAction(constraint) && std::isfinite(value) && value >= 0.0) {
                    emit constraintParameterEntered(id, constraint, value);
                }
            });
    QObject::connect(&uiManager_, &UI::UIManager::editorWindowClosed, this,
                     &UIController::handleMainEditorClosed);
    QObject::connect(&uiManager_, &UI::UIManager::lightEditorClosed, this,
                     &UIController::handleLightEditorClosed);
}

void AppUI::UIController::start() {
    if (started_) {
        return;
    }
    started_ = true;
    UI::ApplicationLogger::write(UI::LogLevel::Info, UI::LogCategory::Startup, this,
                                 QStringLiteral("Loading settings and opening the start page"));
    settings_ = settingsStore_.load(UI::UiLanguage::English);
    notificationManager_.setEnabled(settings_.notificationsEnabled());
    if (!uiManager_.setLanguage(settings_.language())) {
        settings_.setLanguage(UI::UiLanguage::English);
    }
    UI::AppTheme::applyTo(*qApp, settings_.theme());
    uiManager_.setSettings(settings_);
    ensureMainRenderer();

    constexpr int DEMO_DOCUMENT_COUNT = 10;
    documents_.reserve(DEMO_DOCUMENT_COUNT);
    for (int id = 1; id <= DEMO_DOCUMENT_COUNT; ++id) {
        const auto documentId = static_cast<UI::DocumentID>(id);
        documents_.append({documentId, QStringLiteral("Path/%1").arg(id),
                           QStringLiteral("name %1").arg(id), randomDofValue()});
    }
    nextDocumentId_ = DEMO_DOCUMENT_COUNT + 1;

    uiManager_.setStartPageDocuments(startPageDocumentInfos());
    uiManager_.setRecentFiles(recentFilePaths_);
    uiManager_.showStartPage();

    const QStringList arguments = QCoreApplication::arguments();
    for (qsizetype index = FIRST_APPLICATION_ARGUMENT_INDEX; index < arguments.size(); ++index) {
        const QString& argument = arguments.at(index);
        const QFileInfo argumentInfo(argument);
        if (argumentInfo.suffix().compare(QStringLiteral("ourp"), Qt::CaseInsensitive) == 0) {
            openDocumentFile(argument);
        }
    }
}

void AppUI::UIController::notifyUser(const QString& message, const UI::NotificationSeverity severity) {
    notificationManager_.enqueue(message, severity);
}

void AppUI::UIController::notifyUser(const UI::TextId textId, const QString& value,
                                     const UI::NotificationSeverity severity) {
    notifyUser(UI::TranslationManager::translatedText(textId).arg(value), severity);
}

bool AppUI::UIController::markDocumentModified(const UI::DocumentID documentId) {
    if (!isOpen(documentId)) {
        return false;
    }
    ++documentRevisions_[documentId].current;
    return true;
}

bool AppUI::UIController::activateDocumentTab(const UI::DocumentID documentId) {
    if (!mainEditorDocumentIds_.contains(documentId)) {
        return false;
    }
    return uiManager_.activateDocumentTab(documentId);
}

bool AppUI::UIController::isDocumentModified(const UI::DocumentID documentId) const {
    const auto revision = documentRevisions_.value(documentId);
    return revision.current != revision.saved;
}

void AppUI::UIController::setDofValue(const quint64 value) {
    setDofValue(activeMainDocumentId_, value);
}

void AppUI::UIController::setDofValue(const UI::DocumentID documentId, const quint64 value) {
    auto document = findDocument(documentId);
    if (!isOpen(documentId) || document == documents_.end()) {
        return;
    }
    document->dof = value;
    if (mainEditorDocumentIds_.contains(documentId)) {
        if (activeMainDocumentId_ != documentId) {
            activateDocumentTab(documentId);
        }
        if (activeMainDocumentId_ == documentId) {
            uiManager_.setMainEditorDofValue(value);
        }
        return;
    }
    if (lightEditorDocumentIds_.contains(documentId)) {
        uiManager_.setLightEditorDofValue(documentId, value);
    }
}

void AppUI::UIController::setConstraintButtonsVisible(
    const QVector<UI::ConstraintType>& constraints, const bool visible) {
    uiManager_.setConstraintButtonsVisible(constraints, visible);
}

void AppUI::UIController::setToolButtonsHighlighted(const QVector<UI::SketchAction>& actions,
                                                    const bool highlighted) {
    uiManager_.setToolButtonsHighlighted(actions, highlighted);
}

void AppUI::UIController::setActionEnabled(const UI::ActionId actionId, const bool enabled) {
    uiManager_.setActionEnabled(actionId, enabled);
}

void AppUI::UIController::setActionActive(const UI::ActionId actionId, const bool active) {
    uiManager_.setActionActive(actionId, active);
}

void AppUI::UIController::setActionVisible(const UI::ActionId actionId, const bool visible) {
    uiManager_.setActionVisible(actionId, visible);
}

void AppUI::UIController::setMenuEnabled(const UI::ActionId menuAction, const bool enabled) {
    uiManager_.setMenuEnabled(menuAction, enabled);
}

void AppUI::UIController::setMenuVisible(const UI::ActionId menuAction, const bool visible) {
    uiManager_.setMenuVisible(menuAction, visible);
}

void AppUI::UIController::setEditorPanelVisible(const UI::EditorPanel panel,
                                                const bool visible) {
    uiManager_.setEditorPanelVisible(panel, visible);
}

void AppUI::UIController::setDocumentTabCreationEnabled(const bool enabled) {
    uiManager_.setDocumentTabCreationEnabled(enabled);
}

void AppUI::UIController::setDocumentTabCreationVisible(const bool visible) {
    uiManager_.setDocumentTabCreationVisible(visible);
}

void AppUI::UIController::setSketchActionsEnabled(const QVector<UI::SketchAction>& actions,
                                                  const bool enabled) {
    uiManager_.setSketchActionsEnabled(actions, enabled);
}

void AppUI::UIController::setSketchActionsVisible(const QVector<UI::SketchAction>& actions,
                                                  const bool visible) {
    uiManager_.setSketchActionsVisible(actions, visible);
}

void AppUI::UIController::setSketchActionsActive(const QVector<UI::SketchAction>& actions,
                                                 const bool active) {
    uiManager_.setSketchActionsActive(actions, active);
}

void AppUI::UIController::setToolNavigationButtonEnabled(const UI::ToolStackPage page,
                                                         const bool enabled) {
    uiManager_.setToolNavigationButtonEnabled(page, enabled);
}

void AppUI::UIController::setToolNavigationButtonVisible(const UI::ToolStackPage page,
                                                         const bool visible) {
    uiManager_.setToolNavigationButtonVisible(page, visible);
}

void AppUI::UIController::setToolNavigationPage(const UI::ToolStackPage page) {
    uiManager_.setToolNavigationPage(page);
}

void AppUI::UIController::closeDocumentTab(const UI::DocumentID documentId) {
    closeDocument(documentId);
}

bool AppUI::UIController::reportDocumentSaveResult(const UI::DocumentID documentId,
                                                   const QString& fullPath,
                                                   const bool succeeded) {
    auto pending = pendingSaves_.find(documentId);
    if (pending == pendingSaves_.end()) {
        return false;
    }
    const QString reportedPath = QDir::cleanPath(QFileInfo(fullPath).absoluteFilePath());
    if (reportedPath != pending->path) {
        return false;
    }

    const PendingSave save = pending.value();
    pendingSaves_.erase(pending);
    auto document = findDocument(documentId);
    if (!succeeded) {
        notifyUser(UI::TextId::DocumentSaveFailed, {}, UI::NotificationSeverity::Error);
        cancelCloseIntent(save.closeIntent);
        return true;
    }
    if (!isOpen(documentId) || document == documents_.end()) {
        return false;
    }
    document->path = save.path;
    uiManager_.updateDocumentTabInfo(*document);
    const bool unchangedSinceSaveStarted =
        documentRevisions_.value(documentId).current == save.documentRevision;
    if (unchangedSinceSaveStarted) {
        documentRevisions_[documentId].saved = save.documentRevision;
    }
    uiManager_.setStartPageDocuments(startPageDocumentInfos());
    addRecentFile(save.path);
    if (unchangedSinceSaveStarted) {
        finishCloseIntent(documentId, save.closeIntent);
    } else if (save.closeIntent != CloseIntent::None) {
        requestCloseConfirmation(documentId, save.closeIntent);
    }
    return true;
}

void AppUI::UIController::handleMainActiveDocumentChanged(const UI::DocumentID documentId) {
    if (documentId != 0 && !mainEditorDocumentIds_.contains(documentId)) {
        return;
    }
    activeMainDocumentId_ = documentId;
    const auto document = findDocument(documentId);
    uiManager_.setMainEditorDofValue(document == documents_.end() ? 0 : document->dof.value_or(0));
    publishDocumentActionState(documentId);
    emit activeDocumentChanged(documentId);
}

void AppUI::UIController::handleActionRequest(const UI::ActionRequest& request) {
    switch (request.id) {
    case UI::ActionId::OpenDocumentFile:
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            openDocumentFile(*path);
        }
        return;
    case UI::ActionId::OpenScriptFile:
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            openScriptFile(*path);
        }
        return;
    case UI::ActionId::CreateDocument:
        if (const auto *name = std::get_if<QString>(&request.payload)) {
            createDocument(*name);
        } else if (std::holds_alternative<std::monostate>(request.payload)) {
            createNewDocument();
        }
        return;
    case UI::ActionId::SaveDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            requestDocumentSave(*documentId);
        } else if (std::holds_alternative<std::monostate>(request.payload)) {
            requestDocumentSave(activeMainDocumentId_);
        }
        return;
    case UI::ActionId::Undo:
    case UI::ActionId::Redo: {
        UI::DocumentID documentId = activeMainDocumentId_;
        if (const auto *requestedDocumentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentId = *requestedDocumentId;
        } else if (!std::holds_alternative<std::monostate>(request.payload)) {
            return;
        }
        if (!isOpen(documentId)) {
            return;
        }
        const UI::TextId notification = request.id == UI::ActionId::Undo
                                           ? UI::TextId::NotificationUndoRequested
                                           : UI::TextId::NotificationRedoRequested;
        notifyUser(notification, {});
        return;
    }
    case UI::ActionId::SaveAllDocuments:
        if (std::holds_alternative<std::monostate>(request.payload)) {
            emit saveAllDocumentsRequested();
        }
        return;
    case UI::ActionId::ExportPng:
    case UI::ActionId::ExportJpg:
    case UI::ActionId::ExportPdf:
    case UI::ActionId::ExportSvg:
    case UI::ActionId::ExportOurPaint: {
        UI::DocumentID documentId = activeMainDocumentId_;
        if (const auto *requestedDocumentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentId = *requestedDocumentId;
        } else if (!std::holds_alternative<std::monostate>(request.payload)) {
            return;
        }
        requestDocumentExport(documentId, request.id);
        return;
    }
    case UI::ActionId::SelectDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            openDocument(*documentId);
        }
        return;
    case UI::ActionId::RenameDocument:
        if (const auto *renameRequest = std::get_if<UI::DocumentRenamePayload>(&request.payload)) {
            renameDocument(renameRequest->documentId, renameRequest->name);
        } else if (const auto *pathRenameRequest =
                       std::get_if<UI::DocumentRenameByPathPayload>(&request.payload)) {
            const auto document = findDocument(pathRenameRequest->path);
            if (document != documents_.end()) {
                renameDocument(document->id, pathRenameRequest->name);
            }
        }
        return;
    case UI::ActionId::CloseDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            closeDocument(*documentId);
        }
        return;
    case UI::ActionId::DeleteDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            deleteDocument(*documentId);
        } else if (const auto *path = std::get_if<QString>(&request.payload)) {
            const auto document = findDocument(*path);
            if (document != documents_.end()) {
                deleteDocument(document->id);
            }
        }
        return;
    case UI::ActionId::DetachDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            detachDocument(*documentId);
        }
        return;
    case UI::ActionId::ReturnDocumentToMain:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            returnDocumentToMain(*documentId);
        }
        return;
    case UI::ActionId::ActivateSketchAction:
        if (const auto *action = std::get_if<UI::SketchAction>(&request.payload)) {
            handleToolActivatedForDocument(activeMainDocumentId_, *action);
        } else if (const auto *documentAction = std::get_if<UI::DocumentSketchPayload>(&request.payload)) {
            handleToolActivatedForDocument(documentAction->documentId, documentAction->action);
        }
        return;
    case UI::ActionId::UpdateSettings:
        if (const auto *settingsChange = std::get_if<UI::SettingsChangePayload>(&request.payload)) {
            handleSettingChanged(*settingsChange);
        }
        return;
    default:
        return;
    }
}

void AppUI::UIController::publishDocumentActionState(const UI::DocumentID documentId) {
    const bool available = documentId != 0 && isOpen(documentId);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::SaveDocument, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::OpenExportMenu, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::ReturnDocumentToMain,
                                        lightEditorDocumentIds_.contains(documentId));
    uiManager_.setUndoRedoEnabled(documentId, available, available);
}

void AppUI::UIController::handleMainEditorClosed() {
    activeMainDocumentId_ = 0;
    emit activeDocumentChanged(0);
}

void AppUI::UIController::handleLightEditorClosed(const UI::DocumentID documentId) {
    lightRenderers_.remove(documentId);
    if (lightEditorDocumentIds_.remove(documentId) && !mainEditorDocumentIds_.contains(documentId)) {
        documentRevisions_.remove(documentId);
    }
}

void AppUI::UIController::handleToolActivatedForDocument(const UI::DocumentID documentId,
                                                          const UI::SketchAction action) {
    if (!isOpen(documentId) || !UI::isValidSketchAction(action)) {
        return;
    }
    setToolButtonsHighlighted({action}, true);
    emit activeToolChanged(action);
    const QString toolName = std::visit([](const auto type) {
        return UI::displayName(type);
    }, action);
    notifyUser(UI::TextId::NotificationToolSelected, toolName);

    const auto *constraint = std::get_if<UI::ConstraintType>(&action);
    const bool needsParameterInput = constraint &&
        (*constraint == UI::ConstraintType::Angle ||
         std::find(UI::DISTANCE_CONSTRAINT_TYPES.cbegin(),
                   UI::DISTANCE_CONSTRAINT_TYPES.cend(), *constraint) !=
             UI::DISTANCE_CONSTRAINT_TYPES.cend());
    if (needsParameterInput) {
        if (isOpen(documentId)) {
            uiManager_.showParameterInput(documentId, *constraint);
        }
    }
}

void AppUI::UIController::ensureMainRenderer() {
    if (mainRenderer_) {
        return;
    }
    mainRenderer_ = createRenderer();
    uiManager_.setMainEditorWindowRender(mainRenderer_);
}

::Render::ViewportWindow *AppUI::UIController::createRenderer() {
    auto *renderer = new ::Render::ViewportWindow;
    connect(renderer, &::Render::ViewportWindow::renderFailed, this, [](const QString& message) {
        qWarning().noquote() << message;
    });
    applyRenderSettings(*renderer);
    return renderer;
}

void AppUI::UIController::applyRenderSettings(::Render::ViewportWindow& renderer) const {
    renderer.setGrid(settings_.gridEnabled(), settings_.gridStep());
    const auto& colors = UI::AppTheme::currentPalette();
    renderer.setRenderColors(colors.renderBackground, colors.gridLine);
}

void AppUI::UIController::handleSettingChanged(const UI::SettingsChangePayload& change) {
    auto updated = settings_;
    if (!settingsStore_.apply(updated, change.category, change.field, change.value)) {
        uiManager_.setSettings(settings_);
        return;
    }
    if (updated == settings_) {
        return;
    }
    if (change.field == UI::SettingsField::Language && !uiManager_.setLanguage(updated.language())) {
        uiManager_.setSettings(settings_);
        return;
    }

    settings_ = updated;
    if (change.field == UI::SettingsField::Theme) {
        UI::AppTheme::applyTo(*qApp, settings_.theme());
    } else if (change.field == UI::SettingsField::NotificationsEnabled) {
        notificationManager_.setEnabled(settings_.notificationsEnabled());
    } else if (change.field == UI::SettingsField::DefaultScriptsDirectory ||
               change.field == UI::SettingsField::DefaultProjectsDirectory) {
        uiManager_.setSettings(settings_);
    }
    if (change.field == UI::SettingsField::GridEnabled ||
        change.field == UI::SettingsField::GridStep ||
        change.field == UI::SettingsField::Theme) {
        if (mainRenderer_) {
            applyRenderSettings(*mainRenderer_);
        }
        for (const auto& renderer : std::as_const(lightRenderers_)) {
            if (renderer) {
                applyRenderSettings(*renderer);
            }
        }
    }
    settingsStore_.save(settings_, change.field);
}

QVector<UI::DocumentInfo>::iterator AppUI::UIController::findDocument(const UI::DocumentID documentId) {
    return std::find_if(documents_.begin(), documents_.end(), [documentId](const auto& document) {
        return document.id == documentId;
    });
}

QVector<UI::DocumentInfo>::iterator AppUI::UIController::findDocument(const QString& path) {
    const QString normalizedPath = QDir::cleanPath(path);
    return std::find_if(documents_.begin(), documents_.end(), [&normalizedPath](const auto& document) {
        return !document.path.isEmpty() && QDir::cleanPath(document.path) == normalizedPath;
    });
}

QVector<UI::DocumentFileInfo> AppUI::UIController::startPageDocumentInfos() const {
    QVector<UI::DocumentFileInfo> documentInfos;
    documentInfos.reserve(documents_.size());
    for (const UI::DocumentInfo& document : documents_) {
        if (!document.path.isEmpty()) {
            documentInfos.append({document.name, document.path});
        }
    }
    return documentInfos;
}

void AppUI::UIController::addRecentFile(const QString& path) {
    if (path.trimmed().isEmpty()) {
        return;
    }
    recentFilePaths_.removeAll(path);
    recentFilePaths_.prepend(path);
    while (recentFilePaths_.size() > MAX_RECENT_FILES) {
        recentFilePaths_.removeLast();
    }
    uiManager_.setRecentFiles(recentFilePaths_);
}

bool AppUI::UIController::isOpen(const UI::DocumentID documentId) const {
    return mainEditorDocumentIds_.contains(documentId) || lightEditorDocumentIds_.contains(documentId);
}

void AppUI::UIController::openDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }

    const UI::DocumentInfo info = *document;
    addRecentFile(info.path);

    if (lightEditorDocumentIds_.contains(documentId)) {
        auto renderer = lightRenderers_.value(documentId);
        if (!renderer) {
            renderer = createRenderer();
            lightRenderers_.insert(documentId, renderer);
        }
        uiManager_.createAndShowLightEditorWindowWithRenderWindow(info, renderer);
        publishDocumentActionState(documentId);
        notifyUser(UI::TextId::NotificationDocumentOpened, info.name);
        return;
    }

    ensureMainRenderer();
    mainEditorDocumentIds_.insert(documentId);
    activeMainDocumentId_ = documentId;
    uiManager_.showDocument(info);
    notifyUser(UI::TextId::NotificationDocumentOpened, info.name);
}

void AppUI::UIController::openDocumentFile(const QString& path) {
    const auto existingDocument = findDocument(path);
    if (existingDocument != documents_.cend()) {
        openDocument(existingDocument->id);
        return;
    }

    const QString canonicalPath = DocumentPaths::readableProject(path);
    if (canonicalPath.isEmpty()) {
        return;
    }

    const auto canonicalDocument = findDocument(canonicalPath);
    if (canonicalDocument != documents_.cend()) {
        openDocument(canonicalDocument->id);
        return;
    }

    const QString preferredName = QFileInfo(canonicalPath).completeBaseName();
    const QString documentName = uniqueDocumentName(preferredName);
    if (addDocument(documentName, canonicalPath)) {
        addRecentFile(canonicalPath);
        notifyUser(UI::TextId::NotificationDocumentOpened, documentName);
    }
}

void AppUI::UIController::openScriptFile(const QString& path) {
    const QString canonicalPath = DocumentPaths::readableScript(path);
    if (!canonicalPath.isEmpty()) {
        emit scriptFileOpenRequested(canonicalPath);
    }
}

void AppUI::UIController::renameDocument(const UI::DocumentID documentId, const QString& requestedName) {
    auto document = findDocument(documentId);
    if (document == documents_.end()) {
        return;
    }

    const QString name = normalizedName(requestedName);
    if (name.isEmpty() || !isNameAvailable(name, documentId)) {
        uiManager_.renameDocumentTab(documentId, document->name);
        notifyUser(UI::TranslationManager::translatedText(UI::TextId::InvalidDocumentName));
        return;
    }

    document->name = name;
    uiManager_.renameStartPageDocument(document->path, name);
    uiManager_.renameDocumentTab(documentId, name);
    notifyUser(UI::TextId::NotificationDocumentRenamed, name);
}

void AppUI::UIController::createDocument(const QString& requestedName) {
    const QString name = normalizedName(requestedName);
    if (!addDocument(name, QString())) {
        notifyUser(UI::TranslationManager::translatedText(UI::TextId::InvalidDocumentName));
        return;
    }
    notifyUser(UI::TextId::NotificationDocumentCreated, name);
}

void AppUI::UIController::createNewDocument() {
    QString name;
    do {
        name = QStringLiteral("Untitled-%1").arg(QUuid::createUuid().toString(QUuid::Id128).left(UNTITLED_UUID_PREFIX_LENGTH));
    } while (!isNameAvailable(name));
    if (addDocument(name, QString())) {
        notifyUser(UI::TextId::NotificationDocumentCreated, name);
    }
}

bool AppUI::UIController::addDocument(const QString& name, const QString& path) {
    if (name.isEmpty() || !isNameAvailable(name) ||
        nextDocumentId_ == std::numeric_limits<UI::DocumentID>::max()) {
        return false;
    }

    const UI::DocumentInfo document{nextDocumentId_++, path, name, randomDofValue()};
    documents_.append(document);
    ensureMainRenderer();
    mainEditorDocumentIds_.insert(document.id);
    activeMainDocumentId_ = document.id;
    uiManager_.createDocumentTab(document);
    return true;
}

QString AppUI::UIController::uniqueDocumentName(const QString& preferredName) const {
    const QString baseName = normalizedName(preferredName);
    const QString safeBaseName = baseName.isEmpty() ? QStringLiteral("Untitled") : baseName;
    if (isNameAvailable(safeBaseName)) {
        return safeBaseName;
    }

    for (quint64 suffix = FIRST_DUPLICATE_NAME_SUFFIX; suffix < std::numeric_limits<quint64>::max(); ++suffix) {
        const QString ending = QStringLiteral(" (%1)").arg(suffix);
        QString prefix = safeBaseName.left(MAX_DOCUMENT_NAME_LENGTH - ending.size());
        if (!prefix.isEmpty() && prefix.back().isHighSurrogate()) {
            prefix.chop(1);
        }
        const QString candidate = prefix + ending;
        if (isNameAvailable(candidate)) {
            return candidate;
        }
    }
    return {};
}

void AppUI::UIController::requestDocumentSave(const UI::DocumentID documentId,
                                              const CloseIntent closeIntent) {
    const auto document = findDocument(documentId);
    if (!isOpen(documentId) || document == documents_.cend()) {
        cancelCloseIntent(closeIntent);
        return;
    }
    if (pendingSaves_.contains(documentId)) {
        if (closeIntent != CloseIntent::None) {
            pendingSaves_[documentId].closeIntent = closeIntent;
            pendingCloseIntents_.remove(documentId);
        }
        return;
    }

    if (DocumentPaths::isWritableProject(document->path)) {
        pendingCloseIntents_.remove(documentId);
        beginDocumentSave(documentId, DocumentPaths::projectDestination(document->path), closeIntent);
        return;
    }

    pendingCloseIntents_.insert(documentId, closeIntent);
    if (!uiManager_.showSavePathDialog(*document, initialSavePath(*document))) {
        pendingCloseIntents_.remove(documentId);
        cancelCloseIntent(closeIntent);
    }
}

void AppUI::UIController::handleSavePathSelected(const UI::DocumentID documentId,
                                                const QString& fullPath) {
    const CloseIntent closeIntent = pendingCloseIntents_.value(documentId, CloseIntent::None);
    if (!isOpen(documentId)) {
        pendingCloseIntents_.remove(documentId);
        cancelCloseIntent(closeIntent);
        return;
    }
    auto document = findDocument(documentId);
    if (document == documents_.end()) {
        pendingCloseIntents_.remove(documentId);
        cancelCloseIntent(closeIntent);
        return;
    }
    const QString target = DocumentPaths::projectDestination(fullPath);
    if (target.isEmpty()) {
        if (!uiManager_.showSavePathDialog(
                *document, fullPath,
                UI::TranslationManager::translatedText(UI::TextId::InvalidSaveDocumentPath))) {
            pendingCloseIntents_.remove(documentId);
            cancelCloseIntent(closeIntent);
        }
        return;
    }
    pendingCloseIntents_.remove(documentId);
    beginDocumentSave(documentId, target, closeIntent);
}

void AppUI::UIController::beginDocumentSave(const UI::DocumentID documentId,
                                           const QString& path,
                                           const CloseIntent closeIntent) {
    const QString target = DocumentPaths::projectDestination(path);
    if (!isOpen(documentId) || target.isEmpty() || pendingSaves_.contains(documentId)) {
        cancelCloseIntent(closeIntent);
        return;
    }
    pendingSaves_.insert(documentId,
                          PendingSave{target, closeIntent, documentRevisions_.value(documentId).current});
    emit documentSaveRequested(documentId, target);
}

void AppUI::UIController::handleUnsavedChangesChoice(
    const UI::DocumentID documentId, const UI::UnsavedChangesChoice choice) {
    const auto intent = pendingCloseIntents_.constFind(documentId);
    if (intent == pendingCloseIntents_.cend()) {
        return;
    }
    const CloseIntent closeIntent = intent.value();
    switch (choice) {
    case UI::UnsavedChangesChoice::Save:
        requestDocumentSave(documentId, closeIntent);
        return;
    case UI::UnsavedChangesChoice::Discard:
        pendingCloseIntents_.remove(documentId);
        finishCloseIntent(documentId, closeIntent);
        return;
    case UI::UnsavedChangesChoice::Cancel:
        pendingCloseIntents_.remove(documentId);
        cancelCloseIntent(closeIntent);
        return;
    }
}

void AppUI::UIController::handleApplicationCloseRequested() {
    if (applicationClosePending_) {
        return;
    }
    applicationClosePending_ = true;
    applicationCloseQueue_.clear();
    for (const UI::DocumentInfo& document : documents_) {
        if (isOpen(document.id) && (isDocumentModified(document.id) ||
                                   pendingSaves_.contains(document.id))) {
            applicationCloseQueue_.enqueue(document.id);
        }
    }
    processApplicationClose();
}

void AppUI::UIController::handleLightEditorCloseRequested(const UI::DocumentID documentId) {
    if (!lightEditorDocumentIds_.contains(documentId) || pendingCloseIntents_.contains(documentId)) {
        return;
    }
    if (pendingSaves_.contains(documentId)) {
        pendingSaves_[documentId].closeIntent = CloseIntent::LightEditor;
        return;
    }
    if (!isDocumentModified(documentId)) {
        returnDocumentToMain(documentId);
        return;
    }
    requestCloseConfirmation(documentId, CloseIntent::LightEditor);
}

void AppUI::UIController::requestCloseConfirmation(const UI::DocumentID documentId,
                                                   const CloseIntent closeIntent) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        cancelCloseIntent(closeIntent);
        return;
    }
    pendingCloseIntents_.insert(documentId, closeIntent);
    if (!uiManager_.showUnsavedChanges(*document)) {
        pendingCloseIntents_.remove(documentId);
        cancelCloseIntent(closeIntent);
    }
}

void AppUI::UIController::finishCloseIntent(const UI::DocumentID documentId,
                                            const CloseIntent closeIntent) {
    switch (closeIntent) {
    case CloseIntent::None:
        return;
    case CloseIntent::MainDocument:
        closeDocumentNow(documentId);
        return;
    case CloseIntent::LightEditor:
        returnDocumentToMain(documentId);
        return;
    case CloseIntent::Application:
        if (applicationClosePending_ && !applicationCloseQueue_.isEmpty() &&
            applicationCloseQueue_.head() == documentId) {
            applicationCloseQueue_.dequeue();
            processApplicationClose();
        }
        return;
    }
}

void AppUI::UIController::cancelCloseIntent(const CloseIntent closeIntent) {
    if (closeIntent == CloseIntent::Application) {
        cancelApplicationClose();
    }
}

void AppUI::UIController::processApplicationClose() {
    if (!applicationClosePending_) {
        return;
    }
    while (!applicationCloseQueue_.isEmpty()) {
        const UI::DocumentID documentId = applicationCloseQueue_.head();
        if (!isOpen(documentId)) {
            applicationCloseQueue_.dequeue();
            continue;
        }
        if (pendingSaves_.contains(documentId)) {
            pendingSaves_[documentId].closeIntent = CloseIntent::Application;
            return;
        }
        if (!isDocumentModified(documentId)) {
            applicationCloseQueue_.dequeue();
            continue;
        }
        const auto document = findDocument(documentId);
        if (document == documents_.cend()) {
            applicationCloseQueue_.dequeue();
            continue;
        }
        requestCloseConfirmation(documentId, CloseIntent::Application);
        return;
    }

    applicationClosePending_ = false;
    uiManager_.approveApplicationClose();
}

void AppUI::UIController::cancelApplicationClose() {
    applicationClosePending_ = false;
    applicationCloseQueue_.clear();
    for (auto iter = pendingCloseIntents_.begin(); iter != pendingCloseIntents_.end();) {
        if (iter.value() == CloseIntent::Application) {
            iter = pendingCloseIntents_.erase(iter);
        } else {
            ++iter;
        }
    }
}

QString AppUI::UIController::initialSavePath(const UI::DocumentInfo& document) const {
    if (QFileInfo(document.path).isAbsolute()) {
        return document.path;
    }

    QString directory = settings_.defaultProjectsDirectory();
    if (directory.isEmpty()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    return QDir(directory).filePath(document.name + QStringLiteral(".ourp"));
}

void AppUI::UIController::requestDocumentExport(const UI::DocumentID documentId,
                                                const UI::ActionId action) {
    const QString extension = exportExtension(action);
    if (!isOpen(documentId) || extension.isEmpty()) {
        return;
    }
    emit documentExportRequested(documentId, extension);
}

void AppUI::UIController::closeDocument(const UI::DocumentID documentId) {
    if (!mainEditorDocumentIds_.contains(documentId)) {
        return;
    }
    if (pendingCloseIntents_.contains(documentId)) {
        return;
    }
    if (pendingSaves_.contains(documentId)) {
        pendingSaves_[documentId].closeIntent = CloseIntent::MainDocument;
        return;
    }
    if (isDocumentModified(documentId)) {
        requestCloseConfirmation(documentId, CloseIntent::MainDocument);
        return;
    }
    closeDocumentNow(documentId);
}

void AppUI::UIController::closeDocumentNow(const UI::DocumentID documentId) {
    if (!mainEditorDocumentIds_.contains(documentId)) {
        return;
    }
    const auto document = findDocument(documentId);
    const QString documentName = document == documents_.cend() ? QString() : document->name;
    mainEditorDocumentIds_.remove(documentId);
    documentRevisions_.remove(documentId);
    uiManager_.closeDocumentTab(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    if (!documentName.isEmpty()) {
        notifyUser(UI::TextId::NotificationDocumentClosed, documentName);
    }
}

void AppUI::UIController::deleteDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.end()) {
        return;
    }

    const QString documentName = document->name;
    recentFilePaths_.removeAll(document->path);
    uiManager_.setRecentFiles(recentFilePaths_);
    mainEditorDocumentIds_.remove(documentId);
    documents_.erase(document);
    if (!lightEditorDocumentIds_.contains(documentId)) {
        documentRevisions_.remove(documentId);
    }
    uiManager_.setStartPageDocuments(startPageDocumentInfos());
    uiManager_.closeDocumentTab(documentId);
    uiManager_.closeLightEditorWindow(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    notifyUser(UI::TextId::NotificationDocumentRemoved, documentName);
}

void AppUI::UIController::detachDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend() || !isOpen(documentId)) {
        return;
    }

    if (lightEditorDocumentIds_.contains(documentId)) {
        auto renderer = lightRenderers_.value(documentId);
        if (!renderer) {
            renderer = createRenderer();
            lightRenderers_.insert(documentId, renderer);
        }
        uiManager_.createAndShowLightEditorWindowWithRenderWindow(*document, renderer);
        publishDocumentActionState(documentId);
        return;
    }

    mainEditorDocumentIds_.remove(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    auto *renderer = createRenderer();
    lightRenderers_.insert(documentId, renderer);
    lightEditorDocumentIds_.insert(documentId);
    uiManager_.createAndShowLightEditorWindowWithRenderWindow(*document, renderer);
    uiManager_.setLightEditorDofValue(documentId, document->dof.value_or(0));
    publishDocumentActionState(documentId);
}

void AppUI::UIController::returnDocumentToMain(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend() || !lightEditorDocumentIds_.contains(documentId)) {
        return;
    }

    lightEditorDocumentIds_.remove(documentId);
    lightRenderers_.remove(documentId);
    ensureMainRenderer();
    mainEditorDocumentIds_.insert(documentId);
    activeMainDocumentId_ = documentId;
    uiManager_.showDocument(*document);
    uiManager_.closeLightEditorWindow(documentId);
}

QString AppUI::UIController::normalizedName(const QString& name) const {
    const QString normalized = name.trimmed().normalized(QString::NormalizationForm_C);
    if (normalized.isEmpty() || normalized.size() > MAX_DOCUMENT_NAME_LENGTH ||
        normalized == QStringLiteral(".") || normalized == QStringLiteral("..") ||
        normalized.endsWith(QLatin1Char('.')) ||
        std::any_of(normalized.cbegin(), normalized.cend(), [](const QChar ch) {
            return ch.category() == QChar::Other_Control || QStringLiteral("<>:\"/\\|?*").contains(ch);
        })) {
        return {};
    }
    return normalized;
}

bool AppUI::UIController::isNameAvailable(const QString& name,
                                         const UI::DocumentID excludedDocumentId) const {
    for (const auto& document : documents_) {
        if (document.id != excludedDocumentId &&
            document.name.compare(name, Qt::CaseInsensitive) == 0) {
            return false;
        }
    }
    return true;
}
