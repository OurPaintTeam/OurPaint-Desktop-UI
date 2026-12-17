#include "WebController.h"

#include "../Render/ViewportWindow.h"

#include <Appearance/AppTheme.h>

#include <QApplication>
#include <QCoreApplication>
#include <QWindow>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
    constexpr UI::DocumentID DEMO_DOCUMENT_COUNT = 10;
    constexpr int DOCUMENT_ID_WIDTH = 3;
    constexpr int DOCUMENT_ID_BASE = 10;
    constexpr double DEFAULT_GRID_STEP = 1.0;
    constexpr double DEFAULT_SNAP_STEP = 1.0;
    constexpr int MINIMUM_SOLVER_VALUE = static_cast<int>(UI::SolverAlgorithm::ML);
    constexpr int MAXIMUM_SOLVER_VALUE = static_cast<int>(UI::SolverAlgorithm::NewtonGauss);
    constexpr int MINIMUM_LANGUAGE_VALUE = static_cast<int>(UI::UiLanguage::English);
    constexpr int MAXIMUM_LANGUAGE_VALUE = static_cast<int>(UI::UiLanguage::Belarusian);
    constexpr int MINIMUM_THEME_VALUE = static_cast<int>(UI::ThemeVariant::Main);
    constexpr int MAXIMUM_THEME_VALUE = static_cast<int>(UI::ThemeVariant::Light);

    QString documentName(const UI::DocumentID documentId) {
        return QStringLiteral("Web Document %1").arg(documentId, DOCUMENT_ID_WIDTH,
                                                       DOCUMENT_ID_BASE, QLatin1Char('0'));
    }

    QString documentPath(const UI::DocumentID documentId) {
        return QStringLiteral("/web/documents/Document_%1.ourp")
            .arg(documentId, DOCUMENT_ID_WIDTH, DOCUMENT_ID_BASE, QLatin1Char('0'));
    }
}

AppUI::WebController::WebController() : QObject(nullptr), uiManager_() {
    connect(&uiManager_, &UI::UIManager::actionRequested,
            this, &WebController::handleActionRequest);
    connect(&uiManager_, &UI::UIManager::startPageShown,
            this, &WebController::refreshStartPageDocuments);
    connect(&uiManager_, &UI::UIManager::activeDocumentChanged,
            this, &WebController::handleActiveDocumentChanged);
    connect(&uiManager_, &UI::UIManager::savePathSelected,
            this, &WebController::handleSavePathSelected);
    connect(&uiManager_, &UI::UIManager::applicationCloseRequested, this, [this]() {
        uiManager_.approveApplicationClose();
    });
    connect(&uiManager_, &UI::UIManager::lightEditorCloseRequested,
            &uiManager_, &UI::UIManager::approveLightEditorClose);
    connect(&uiManager_, &UI::UIManager::editorWindowClosed,
            QCoreApplication::instance(), &QCoreApplication::quit);
    connect(&uiManager_, &UI::UIManager::lightEditorClosed,
            this, &WebController::handleLightEditorClosed);
    connect(&uiManager_, &UI::UIManager::parameterAccepted,
            this, &WebController::constraintParameterAccepted);
}

void AppUI::WebController::start() {
    if (started_) {
        return;
    }
    started_ = true;

    settings_.setLanguage(UI::UiLanguage::English);
    settings_.setTheme(UI::ThemeVariant::Main);
    settings_.setSolver(UI::SolverAlgorithm::ML);
    settings_.setNotificationsEnabled(false);
    settings_.setGridEnabled(true);
    settings_.setGridStep(DEFAULT_GRID_STEP);
    settings_.setSnapEnabled(false);
    settings_.setSnapStep(DEFAULT_SNAP_STEP);
    uiManager_.setSettings(settings_);

    uiManager_.setMainEditorWindowRender(new Render::ViewportWindow);
    createDemoDocuments();
    refreshStartPageDocuments();

    for (const UI::DocumentInfo& document : std::as_const(documents_)) {
        uiManager_.createDocumentTab(document);
    }
    if (!documents_.isEmpty()) {
        uiManager_.showDocument(documents_.first());
    } else {
        uiManager_.showStartPage();
    }
}

AppUI::WebController::DocumentIterator AppUI::WebController::findDocument(
    const UI::DocumentID documentId) {
    return std::find_if(documents_.begin(), documents_.end(), [documentId](const auto& document) {
        return document.id == documentId;
    });
}

AppUI::WebController::ConstDocumentIterator AppUI::WebController::findDocument(
    const UI::DocumentID documentId) const {
    return std::find_if(documents_.cbegin(), documents_.cend(), [documentId](const auto& document) {
        return document.id == documentId;
    });
}

void AppUI::WebController::createDemoDocuments() {
    documents_.reserve(static_cast<qsizetype>(DEMO_DOCUMENT_COUNT));
    for (UI::DocumentID documentId = 1; documentId <= DEMO_DOCUMENT_COUNT; ++documentId) {
        documents_.append({documentId, documentPath(documentId), documentName(documentId),
                           std::nullopt});
    }
    nextDocumentId_ = DEMO_DOCUMENT_COUNT + 1;
}

void AppUI::WebController::createDocument(const QString& requestedName) {
    const UI::DocumentID documentId = nextDocumentId_++;
    const QString name = requestedName.trimmed().isEmpty()
                             ? documentName(documentId)
                             : requestedName.trimmed();
    const UI::DocumentInfo document{documentId, documentPath(documentId), name, std::nullopt};
    documents_.append(document);
    uiManager_.createDocumentTab(document);
    refreshStartPageDocuments();
}

void AppUI::WebController::openDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }
    if (detachedDocumentIds_.contains(documentId)) {
        returnDocumentToMain(documentId);
        return;
    }
    uiManager_.showDocument(*document);
}

void AppUI::WebController::detachDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }

    QPointer<QWindow> renderWindow = lightRenderWindows_.value(documentId);
    if (!renderWindow) {
        renderWindow = new Render::ViewportWindow;
        lightRenderWindows_.insert(documentId, renderWindow);
    }
    detachedDocumentIds_.insert(documentId);
    uiManager_.createAndShowLightEditorWindowWithRenderWindow(*document, renderWindow);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::ReturnDocumentToMain, true);
}

void AppUI::WebController::returnDocumentToMain(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }

    detachedDocumentIds_.remove(documentId);
    uiManager_.createDocumentTab(*document);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::ReturnDocumentToMain, false);
    uiManager_.closeLightEditorWindow(documentId);
}

void AppUI::WebController::closeDocument(const UI::DocumentID documentId) {
    if (detachedDocumentIds_.contains(documentId)) {
        detachedDocumentIds_.remove(documentId);
        uiManager_.closeLightEditorWindow(documentId);
        return;
    }
    uiManager_.closeDocumentTab(documentId);
}

void AppUI::WebController::deleteDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }

    uiManager_.closeDocumentTab(documentId);
    uiManager_.closeLightEditorWindow(documentId);
    detachedDocumentIds_.remove(documentId);
    lightRenderWindows_.remove(documentId);
    documents_.erase(document);
    refreshStartPageDocuments();
}

void AppUI::WebController::renameDocument(const UI::DocumentRenamePayload& request) {
    const auto document = findDocument(request.documentId);
    if (document == documents_.cend()) {
        return;
    }

    const QString name = request.name.trimmed();
    if (name.isEmpty()) {
        return;
    }
    document->name = name;
    uiManager_.renameDocumentTab(document->id, name);
    uiManager_.renameStartPageDocument(document->path, name);
}

void AppUI::WebController::updateSettings(const UI::SettingsChangePayload& change) {
    if (change.category != UI::SettingsData::categoryFor(change.field)) {
        uiManager_.setSettings(settings_);
        return;
    }

    UI::SettingsData updatedSettings = settings_;
    bool valid = true;
    const int intValue = change.value.toInt();
    const double doubleValue = change.value.toDouble();
    switch (change.field) {
    case UI::SettingsField::DefaultScriptsDirectory:
        updatedSettings.setDefaultScriptsDirectory(change.value.toString());
        break;
    case UI::SettingsField::DefaultProjectsDirectory:
        updatedSettings.setDefaultProjectsDirectory(change.value.toString());
        break;
    case UI::SettingsField::Solver:
        valid = intValue >= MINIMUM_SOLVER_VALUE && intValue <= MAXIMUM_SOLVER_VALUE;
        if (valid) {
            updatedSettings.setSolver(static_cast<UI::SolverAlgorithm>(intValue));
        }
        break;
    case UI::SettingsField::Language:
        valid = intValue >= MINIMUM_LANGUAGE_VALUE && intValue <= MAXIMUM_LANGUAGE_VALUE;
        if (valid) {
            updatedSettings.setLanguage(static_cast<UI::UiLanguage>(intValue));
        }
        break;
    case UI::SettingsField::Theme:
        valid = intValue >= MINIMUM_THEME_VALUE && intValue <= MAXIMUM_THEME_VALUE;
        if (valid) {
            updatedSettings.setTheme(static_cast<UI::ThemeVariant>(intValue));
        }
        break;
    case UI::SettingsField::GridStep:
        valid = std::isfinite(doubleValue) && doubleValue >= UI::SettingsData::MINIMUM_STEP &&
                doubleValue <= UI::SettingsData::MAXIMUM_STEP;
        if (valid) {
            updatedSettings.setGridStep(doubleValue);
        }
        break;
    case UI::SettingsField::SnapStep:
        valid = std::isfinite(doubleValue) && doubleValue >= UI::SettingsData::MINIMUM_STEP &&
                doubleValue <= UI::SettingsData::MAXIMUM_STEP;
        if (valid) {
            updatedSettings.setSnapStep(doubleValue);
        }
        break;
    default:
        valid = updatedSettings.setFlag(change.field, change.value.toBool());
        break;
    }

    if (!valid || (change.field == UI::SettingsField::Language &&
                   !uiManager_.setLanguage(updatedSettings.language()))) {
        uiManager_.setSettings(settings_);
        return;
    }

    settings_ = updatedSettings;
    if (change.field == UI::SettingsField::Theme) {
        UI::AppTheme::applyTo(*qApp, settings_.theme());
    }
    uiManager_.setSettings(settings_);
}

void AppUI::WebController::handleActionRequest(const UI::ActionRequest& request) {
    switch (request.id) {
    case UI::ActionId::OpenDocumentFile:
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            const auto document = std::find_if(documents_.cbegin(), documents_.cend(),
                                               [path](const UI::DocumentInfo& candidate) {
                return candidate.path == *path;
            });
            if (document != documents_.cend()) {
                openDocument(document->id);
            }
        }
        return;
    case UI::ActionId::CreateDocument:
        if (const auto *name = std::get_if<QString>(&request.payload)) {
            createDocument(*name);
        } else {
            createDocument();
        }
        return;
    case UI::ActionId::SelectDocument:
        if (const auto *documentId = std::get_if<UI::DocumentID>(&request.payload)) {
            openDocument(*documentId);
        }
        return;
    case UI::ActionId::RenameDocument:
        if (const auto *renameRequest = std::get_if<UI::DocumentRenamePayload>(&request.payload)) {
            renameDocument(*renameRequest);
        } else if (const auto *pathRenameRequest =
                       std::get_if<UI::DocumentRenameByPathPayload>(&request.payload)) {
            const auto document = std::find_if(documents_.cbegin(), documents_.cend(),
                                               [pathRenameRequest](const UI::DocumentInfo& candidate) {
                return candidate.path == pathRenameRequest->path;
            });
            if (document != documents_.cend()) {
                renameDocument({document->id, pathRenameRequest->name});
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
            const auto document = std::find_if(documents_.cbegin(), documents_.cend(),
                                               [path](const UI::DocumentInfo& candidate) {
                return candidate.path == *path;
            });
            if (document != documents_.cend()) {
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
    case UI::ActionId::UpdateSettings:
        if (const auto *change = std::get_if<UI::SettingsChangePayload>(&request.payload)) {
            updateSettings(*change);
        }
        return;
    case UI::ActionId::SaveDocument: {
        const auto document = findDocument(activeDocumentId_);
        if (document != documents_.cend()) {
            uiManager_.showSavePathDialog(*document, document->path);
        }
        return;
    }
    default:
        return;
    }
}

void AppUI::WebController::handleActiveDocumentChanged(const UI::DocumentID documentId) {
    activeDocumentId_ = documentId;
    const bool available = documentId != 0 && findDocument(documentId) != documents_.cend() &&
                           !detachedDocumentIds_.contains(documentId);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::SaveDocument, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::OpenExportMenu, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::ReturnDocumentToMain, false);
    uiManager_.setUndoRedoEnabled(documentId, available, available);
    emit activeDocumentChanged(documentId);
}

void AppUI::WebController::handleSavePathSelected(const UI::DocumentID documentId,
                                                  const QString& fullPath) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend() || fullPath.trimmed().isEmpty()) {
        return;
    }

    document->path = fullPath;
    uiManager_.updateDocumentTabInfo(*document);
    refreshStartPageDocuments();
}

void AppUI::WebController::handleLightEditorClosed(const UI::DocumentID documentId) {
    detachedDocumentIds_.remove(documentId);
    lightRenderWindows_.remove(documentId);
}

void AppUI::WebController::refreshStartPageDocuments() {
    QVector<UI::DocumentFileInfo> documentFiles;
    documentFiles.reserve(documents_.size());
    for (const UI::DocumentInfo& document : std::as_const(documents_)) {
        if (!document.path.isEmpty()) {
            documentFiles.append({document.name, document.path});
        }
    }
    uiManager_.setStartPageDocuments(documentFiles);
}
