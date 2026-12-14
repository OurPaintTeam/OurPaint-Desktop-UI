#include "UIController.h"

#include <Actions/ActionCatalog.h>
#include <Appearance/AppTheme.h>
#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>
#include "DocumentPaths.h"
#include <Localization/TranslationManager.h>

#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QUndoCommand>
#include <QUuid>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace {
    constexpr int MAX_DOCUMENT_NAME_LENGTH = 200;
    constexpr UI::DocumentID MAIN_RENDERER_DOCUMENT_ID = 0;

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
        uiManager_.setStartPageDocuments(documents_);
    });
    QObject::connect(&uiManager_, &UI::UIManager::activeDocumentChanged, this,
                     &UIController::handleMainActiveDocumentChanged);
    connect(&documentHistory_, &DocumentHistory::stateChanged, this, &UIController::publishUndoRedoState);
    connect(&uiManager_, &UI::UIManager::savePathSelected,
            this, &UIController::handleSavePathSelected);
    connect(&uiManager_, &UI::UIManager::savePathCanceled,
            this, &UIController::handleSavePathCanceled);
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

    constexpr int DEMO_DOCUMENT_COUNT = 10;
    documents_.reserve(DEMO_DOCUMENT_COUNT);
    for (int id = 1; id <= DEMO_DOCUMENT_COUNT; ++id) {
        const auto documentId = static_cast<UI::DocumentID>(id);
        documents_.append({documentId, QStringLiteral("Path/%1").arg(id),
                           QStringLiteral("name %1").arg(id)});
        scenes_.insert(documentId, std::make_shared<Core::Scene>());
        documentTools_.insert(documentId, UI::PrimitiveType::Point);
    }
    nextDocumentId_ = DEMO_DOCUMENT_COUNT + 1;

    uiManager_.setStartPageDocuments(documents_);
    if (!addDocument(QStringLiteral("Sketch"), QString())) {
        UI::ApplicationLogger::write(UI::LogLevel::Error, UI::LogCategory::Startup, this,
                                     QStringLiteral("Could not create the initial Sketch document"));
        uiManager_.showStartPage();
    }
}

void AppUI::UIController::notifyUser(const QString& message) {
    notificationManager_.enqueue(message);
}

void AppUI::UIController::notifyUser(const UI::TextId textId, const QString& value) {
    notifyUser(UI::TranslationManager::translatedText(textId).arg(value));
}

bool AppUI::UIController::pushDocumentCommand(
    const UI::DocumentID documentId, std::unique_ptr<QUndoCommand> command) {
    if (!command || !isOpen(documentId)) {
        return false;
    }
    documentHistory_.ensureDocument(documentId);
    return documentHistory_.pushCommand(documentId, std::move(command));
}

void AppUI::UIController::setDofValue(const quint64 value) {
    setDofValue(activeMainDocumentId_, value);
}

void AppUI::UIController::setDofValue(const UI::DocumentID documentId, const quint64 value) {
    if (!isOpen(documentId)) {
        return;
    }
    documentDof_.insert(documentId, value);
    if (mainRenderDocumentIds_.contains(documentId)) {
        if (activeMainDocumentId_ == documentId) {
            uiManager_.setMainEditorDofValue(value);
        }
        return;
    }
    if (lightRenderers_.contains(documentId) && lightRenderers_.value(documentId)) {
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
        notifyUser(UI::TextId::DocumentSaveFailed, {});
        cancelCloseIntent(save.closeIntent);
        return true;
    }
    if (!isOpen(documentId) || document == documents_.end()) {
        return false;
    }
    document->path = save.path;
    const bool unchangedSinceSaveStarted =
        documentHistory_.state(documentId).revision == save.documentRevision;
    if (unchangedSinceSaveStarted) {
        documentHistory_.markClean(documentId);
    }
    uiManager_.setStartPageDocuments(documents_);
    if (unchangedSinceSaveStarted) {
        finishCloseIntent(documentId, save.closeIntent);
    } else if (save.closeIntent != CloseIntent::None) {
        requestCloseConfirmation(documentId, save.closeIntent);
    }
    return true;
}

void AppUI::UIController::handleMainActiveDocumentChanged(const UI::DocumentID documentId) {
    if (documentId != 0 && !mainRenderDocumentIds_.contains(documentId)) {
        return;
    }
    activeMainDocumentId_ = documentId;
    if (mainRenderer_) {
        mainRenderer_->setScene(sceneFor(documentId));
        applyInteractionTool(*mainRenderer_, documentTools_.value(documentId, UI::PrimitiveType::Point));
    }
    uiManager_.setMainEditorDofValue(documentDof_.value(documentId));
    publishUndoRedoState(documentId);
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
    case UI::ActionId::Undo:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentHistory_.undo(*documentId);
        } else if (std::holds_alternative<std::monostate>(request.payload)) {
            documentHistory_.undo(activeMainDocumentId_);
        }
        return;
    case UI::ActionId::Redo:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentHistory_.redo(*documentId);
        } else if (std::holds_alternative<std::monostate>(request.payload)) {
            documentHistory_.redo(activeMainDocumentId_);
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

void AppUI::UIController::publishUndoRedoState(const UI::DocumentID documentId) {
    const DocumentHistoryState state = documentHistory_.state(documentId);
    uiManager_.setUndoRedoEnabled(documentId, state.canUndo, state.canRedo);
    const bool available = documentId != 0 && isOpen(documentId);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::SaveDocument, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::OpenExportMenu, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::ReturnDocumentToMain,
                                        lightRenderers_.value(documentId));
}

void AppUI::UIController::handleMainEditorClosed() {
    activeMainDocumentId_ = 0;
    emit activeDocumentChanged(0);
}

void AppUI::UIController::handleLightEditorClosed(const UI::DocumentID documentId) {
    if (lightRenderers_.remove(documentId) && !mainRenderDocumentIds_.contains(documentId)) {
        documentHistory_.removeDocument(documentId);
    }
}

void AppUI::UIController::handleToolActivatedForDocument(const UI::DocumentID documentId,
                                                          const UI::SketchAction action) {
    if (!isOpen(documentId) || !UI::isValidSketchAction(action)) {
        return;
    }
    documentTools_.insert(documentId, action);
    setToolButtonsHighlighted({action}, true);
    emit activeToolChanged(action);
    const auto lightRenderer = lightRenderers_.value(documentId);
    if (lightRenderer) {
        applyInteractionTool(*lightRenderer, action);
    } else if (activeMainDocumentId_ == documentId && mainRenderer_) {
        applyInteractionTool(*mainRenderer_, action);
    }
    const QString toolName = std::visit([](const auto type) {
        return UI::displayName(type);
    }, action);
    notifyUser(UI::TextId::NotificationToolSelected, toolName);

    const auto *constraint = std::get_if<UI::ConstraintType>(&action);
    if (constraint && std::find(UI::DISTANCE_CONSTRAINT_TYPES.cbegin(),
                                UI::DISTANCE_CONSTRAINT_TYPES.cend(), *constraint) !=
                          UI::DISTANCE_CONSTRAINT_TYPES.cend()) {
        if (isOpen(documentId)) {
            uiManager_.showParameterInput(documentId, *constraint);
        }
    }
}

void AppUI::UIController::ensureMainRenderer() {
    if (mainRenderer_) {
        return;
    }
    mainRenderer_ = new ::Render::ViewportWidget;
    UI::setWidgetName(*mainRenderer_, UI::WidgetName::RenderCanvas);
    applyRenderSettings(*mainRenderer_);
    connectRenderer(mainRenderer_, MAIN_RENDERER_DOCUMENT_ID);
    mainRenderer_->setScene(sceneFor(activeMainDocumentId_));
    applyInteractionTool(*mainRenderer_, documentTools_.value(activeMainDocumentId_, UI::PrimitiveType::Point));
    uiManager_.setMainEditorRender(mainRenderer_);
}

void AppUI::UIController::connectRenderer(::Render::ViewportWidget *renderer,
                                         const UI::DocumentID fixedDocumentId) {
    if (!renderer) {
        return;
    }

    const auto documentId = [this, fixedDocumentId]() {
        return fixedDocumentId == MAIN_RENDERER_DOCUMENT_ID ? activeMainDocumentId_ : fixedDocumentId;
    };
    connect(renderer, &::Render::ViewportWidget::pointCreationRequested, this,
            [this, renderer, documentId](const Core::Point3 position) {
                const UI::DocumentID id = documentId();
                const auto scene = sceneFor(id);
                if (!scene || !isOpen(id)) {
                    return;
                }
                if (scene->addPoint(position) != Core::INVALID_ELEMENT_ID) {
                    documentHistory_.markModified(id);
                    renderer->update();
                }
            });
    connect(renderer, &::Render::ViewportWidget::lineCreationRequested, this,
            [this, renderer, documentId](const Core::Point3 start, const Core::Point3 end) {
                const UI::DocumentID id = documentId();
                const auto scene = sceneFor(id);
                if (!scene || !isOpen(id)) {
                    return;
                }
                if (scene->addLine(start, end) != Core::INVALID_ELEMENT_ID) {
                    documentHistory_.markModified(id);
                    renderer->update();
                }
            });
    connect(renderer, &::Render::ViewportWidget::auxiliaryToggleRequested, this,
            [this, renderer, documentId](const quint64 entityId) {
                const UI::DocumentID id = documentId();
                const auto scene = sceneFor(id);
                if (!scene || !isOpen(id)) {
                    return;
                }
                if (scene->toggleRole(static_cast<Core::ElementId>(entityId))) {
                    documentHistory_.markModified(id);
                    renderer->update();
                }
            });
}

std::shared_ptr<Core::Scene> AppUI::UIController::sceneFor(const UI::DocumentID documentId) const {
    return scenes_.value(documentId);
}

void AppUI::UIController::applyInteractionTool(::Render::ViewportWidget& renderer,
                                               const UI::SketchAction& action) const {
    if (const auto *primitive = std::get_if<UI::PrimitiveType>(&action)) {
        switch (*primitive) {
        case UI::PrimitiveType::Point:
            renderer.setInteractionTool(::Render::InteractionTool::Point);
            return;
        case UI::PrimitiveType::Line:
            renderer.setInteractionTool(::Render::InteractionTool::Line);
            return;
        default:
            renderer.setInteractionTool(::Render::InteractionTool::Selection);
            return;
        }
    }
    if (const auto *tool = std::get_if<UI::SketchToolType>(&action);
        tool && *tool == UI::SketchToolType::Construction) {
        renderer.setInteractionTool(::Render::InteractionTool::AuxiliaryToggle);
        return;
    }
    renderer.setInteractionTool(::Render::InteractionTool::Selection);
}

void AppUI::UIController::releaseMainRendererIfUnused() {
    if (!mainRenderDocumentIds_.isEmpty()) {
        return;
    }
    uiManager_.clearMainEditorRender();
    mainRenderer_.clear();
    activeMainDocumentId_ = 0;
}

void AppUI::UIController::applyRenderSettings(::Render::ViewportWidget& renderer) const {
    renderer.setConstraintRenderingEnabled(!settings_.hideConstraintRendering());
    renderer.setGrid(settings_.gridEnabled(), settings_.gridStep());
    const auto& colors = UI::AppTheme::currentPalette();
    renderer.setRenderColors(colors.painterBackground, colors.gridLine, QColor(QStringLiteral("#000000")),
                             QColor(QStringLiteral("#0066FF")), QColor(QStringLiteral("#0066FF")));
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
        change.field == UI::SettingsField::HideConstraintRendering ||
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

bool AppUI::UIController::isOpen(const UI::DocumentID documentId) const {
    return mainRenderDocumentIds_.contains(documentId) || lightRenderers_.value(documentId);
}

void AppUI::UIController::openDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }

    const UI::DocumentInfo info = *document;
    documentHistory_.ensureDocument(documentId);

    const auto lightRenderer = lightRenderers_.value(documentId);
    if (lightRenderer) {
        uiManager_.createAndShowLightEditorWindow(info, lightRenderer);
        publishUndoRedoState(documentId);
        notifyUser(UI::TextId::NotificationDocumentOpened, info.name);
        return;
    }

    ensureMainRenderer();
    mainRenderDocumentIds_.insert(documentId);
    activeMainDocumentId_ = documentId;
    uiManager_.showDocument(info);
    notifyUser(UI::TextId::NotificationDocumentOpened, info.name);
}

void AppUI::UIController::openDocumentFile(const QString& path) {
    const QString canonicalPath = DocumentPaths::readableProject(path);
    if (canonicalPath.isEmpty()) {
        return;
    }

    const auto existingDocument = std::find_if(documents_.cbegin(), documents_.cend(),
                                               [&canonicalPath](const UI::DocumentInfo& document) {
                                                   return document.path == canonicalPath;
                                               });
    if (existingDocument != documents_.cend()) {
        openDocument(existingDocument->id);
        return;
    }

    const QString preferredName = QFileInfo(canonicalPath).completeBaseName();
    const QString documentName = uniqueDocumentName(preferredName);
    if (addDocument(documentName, canonicalPath)) {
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
    uiManager_.renameStartPageDocument(documentId, name);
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
        name = QStringLiteral("Untitled-%1").arg(QUuid::createUuid().toString(QUuid::Id128).left(8));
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

    const UI::DocumentInfo document{nextDocumentId_++, path, name};
    documents_.append(document);
    scenes_.insert(document.id, std::make_shared<Core::Scene>());
    documentTools_.insert(document.id, UI::PrimitiveType::Point);
    documentHistory_.ensureDocument(document.id);
    ensureMainRenderer();
    mainRenderDocumentIds_.insert(document.id);
    activeMainDocumentId_ = document.id;
    if (mainRenderer_) {
        mainRenderer_->setScene(sceneFor(document.id));
        applyInteractionTool(*mainRenderer_, documentTools_.value(document.id, UI::PrimitiveType::Point));
    }
    uiManager_.createDocumentTab(document);
    return true;
}

QString AppUI::UIController::uniqueDocumentName(const QString& preferredName) const {
    const QString baseName = normalizedName(preferredName);
    const QString safeBaseName = baseName.isEmpty() ? QStringLiteral("Untitled") : baseName;
    if (isNameAvailable(safeBaseName)) {
        return safeBaseName;
    }

    for (quint64 suffix = 2; suffix < std::numeric_limits<quint64>::max(); ++suffix) {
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

void AppUI::UIController::handleSavePathCanceled(const UI::DocumentID documentId) {
    const CloseIntent closeIntent = pendingCloseIntents_.take(documentId);
    cancelCloseIntent(closeIntent);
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
                          PendingSave{target, closeIntent, documentHistory_.state(documentId).revision});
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
        if (isOpen(document.id) && (documentHistory_.state(document.id).modified ||
                                   pendingSaves_.contains(document.id))) {
            applicationCloseQueue_.enqueue(document.id);
        }
    }
    processApplicationClose();
}

void AppUI::UIController::handleLightEditorCloseRequested(const UI::DocumentID documentId) {
    if (!lightRenderers_.value(documentId) || pendingCloseIntents_.contains(documentId)) {
        return;
    }
    if (pendingSaves_.contains(documentId)) {
        pendingSaves_[documentId].closeIntent = CloseIntent::LightEditor;
        return;
    }
    if (!documentHistory_.state(documentId).modified) {
        uiManager_.approveLightEditorClose(documentId);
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
        uiManager_.approveLightEditorClose(documentId);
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
        if (!documentHistory_.state(documentId).modified) {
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
    if (!mainRenderDocumentIds_.contains(documentId)) {
        return;
    }
    if (pendingCloseIntents_.contains(documentId)) {
        return;
    }
    if (pendingSaves_.contains(documentId)) {
        pendingSaves_[documentId].closeIntent = CloseIntent::MainDocument;
        return;
    }
    if (documentHistory_.state(documentId).modified) {
        requestCloseConfirmation(documentId, CloseIntent::MainDocument);
        return;
    }
    closeDocumentNow(documentId);
}

void AppUI::UIController::closeDocumentNow(const UI::DocumentID documentId) {
    if (!mainRenderDocumentIds_.contains(documentId)) {
        return;
    }
    const auto document = findDocument(documentId);
    const QString documentName = document == documents_.cend() ? QString() : document->name;
    mainRenderDocumentIds_.remove(documentId);
    documentHistory_.removeDocument(documentId);
    uiManager_.closeDocumentTab(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    releaseMainRendererIfUnused();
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
    mainRenderDocumentIds_.remove(documentId);
    documents_.erase(document);
    scenes_.remove(documentId);
    documentTools_.remove(documentId);
    documentDof_.remove(documentId);
    if (!lightRenderers_.contains(documentId)) {
        documentHistory_.removeDocument(documentId);
    }
    uiManager_.setStartPageDocuments(documents_);
    uiManager_.closeDocumentTab(documentId);
    uiManager_.closeLightEditorWindow(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    releaseMainRendererIfUnused();
    notifyUser(UI::TextId::NotificationDocumentRemoved, documentName);
}

void AppUI::UIController::detachDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend() || !isOpen(documentId)) {
        return;
    }

    const auto existingRenderer = lightRenderers_.value(documentId);
    if (existingRenderer) {
        uiManager_.createAndShowLightEditorWindow(*document, existingRenderer);
        publishUndoRedoState(documentId);
        return;
    }

    mainRenderDocumentIds_.remove(documentId);
    if (activeMainDocumentId_ == documentId) {
        activeMainDocumentId_ = 0;
    }
    releaseMainRendererIfUnused();

    auto *renderer = new ::Render::ViewportWidget;
    UI::setWidgetName(*renderer, UI::WidgetName::RenderCanvas);
    applyRenderSettings(*renderer);
    connectRenderer(renderer, documentId);
    renderer->setScene(sceneFor(documentId));
    applyInteractionTool(*renderer, documentTools_.value(documentId, UI::PrimitiveType::Point));
    lightRenderers_.insert(documentId, renderer);
    uiManager_.createAndShowLightEditorWindow(*document, renderer);
    uiManager_.setLightEditorDofValue(documentId, documentDof_.value(documentId));
    publishUndoRedoState(documentId);
}

void AppUI::UIController::returnDocumentToMain(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend() || !lightRenderers_.value(documentId)) {
        return;
    }

    lightRenderers_.remove(documentId);
    ensureMainRenderer();
    mainRenderDocumentIds_.insert(documentId);
    activeMainDocumentId_ = documentId;
    if (mainRenderer_) {
        mainRenderer_->setScene(sceneFor(documentId));
        applyInteractionTool(*mainRenderer_, documentTools_.value(documentId, UI::PrimitiveType::Point));
    }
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
