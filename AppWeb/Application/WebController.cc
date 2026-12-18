#include "WebController.h"

#include "../Render/ViewportWindow.h"

#include <Appearance/AppTheme.h>
#include <Diagnostics/ApplicationLogger.h>

#include <QApplication>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QWindow>

#include <emscripten.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

EM_JS(void, persistBrowserDocument,
      (int documentId, const char *path, const char *name,
       const unsigned char *data, int length), {
    const request = indexedDB.open('OurPaint', 1);
    request.onupgradeneeded = () => {
        const database = request.result;
        if (!database.objectStoreNames.contains('documents')) {
            database.createObjectStore('documents', { keyPath: 'path' });
        }
    };
    request.onsuccess = () => {
        const database = request.result;
        const transaction = database.transaction('documents', 'readwrite');
        transaction.objectStore('documents').put({
            id: documentId,
            path: UTF8ToString(path),
            name: UTF8ToString(name),
            bytes: HEAPU8.slice(data, data + length)
        });
        transaction.oncomplete = () => database.close();
        transaction.onerror = () => {
            console.error('OurPaint could not store a document in browser storage.');
            database.close();
        };
    };
    request.onerror = () => console.error('OurPaint browser storage is unavailable.');
});

EM_JS(void, removeBrowserDocument, (const char *path), {
    const request = indexedDB.open('OurPaint', 1);
    request.onupgradeneeded = () => {
        const database = request.result;
        if (!database.objectStoreNames.contains('documents')) {
            database.createObjectStore('documents', { keyPath: 'path' });
        }
    };
    request.onsuccess = () => {
        const database = request.result;
        const transaction = database.transaction('documents', 'readwrite');
        transaction.objectStore('documents').delete(UTF8ToString(path));
        transaction.oncomplete = () => database.close();
        transaction.onerror = () => {
            console.error('OurPaint could not remove a document from browser storage.');
            database.close();
        };
    };
    request.onerror = () => console.error('OurPaint browser storage is unavailable.');
});

EM_JS(void, loadBrowserDocuments, (), {
    const request = indexedDB.open('OurPaint', 1);
    request.onupgradeneeded = () => {
        const database = request.result;
        if (!database.objectStoreNames.contains('documents')) {
            database.createObjectStore('documents', { keyPath: 'path' });
        }
    };
    request.onsuccess = () => {
        const database = request.result;
        const transaction = database.transaction('documents', 'readonly');
        const recordsRequest = transaction.objectStore('documents').getAll();
        recordsRequest.onsuccess = () => {
            for (const record of recordsRequest.result) {
                const pathBytes = lengthBytesUTF8(record.path) + 1;
                const nameBytes = lengthBytesUTF8(record.name) + 1;
                const pathPointer = _malloc(pathBytes);
                const namePointer = _malloc(nameBytes);
                const bytes = new Uint8Array(record.bytes || 0);
                const dataPointer = _malloc(Math.max(bytes.length, 1));
                stringToUTF8(record.path, pathPointer, pathBytes);
                stringToUTF8(record.name, namePointer, nameBytes);
                if (bytes.length > 0) {
                    HEAPU8.set(bytes, dataPointer);
                }
                Module._ourpaint_restore_document(record.id, pathPointer, namePointer,
                                                  dataPointer, bytes.length);
                _free(pathPointer);
                _free(namePointer);
                _free(dataPointer);
            }
            database.close();
        };
        recordsRequest.onerror = () => {
            console.error('OurPaint could not load browser documents.');
            database.close();
        };
    };
    request.onerror = () => console.error('OurPaint browser storage is unavailable.');
});

EM_JS(void, downloadBrowserDocument,
      (const char *name, const unsigned char *data, int length), {
    const content = HEAPU8.slice(data, data + length);
    const blob = new Blob([content], { type: 'application/octet-stream' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = UTF8ToString(name);
    link.style.display = 'none';
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
});

namespace {
    constexpr UI::DocumentID DEMO_DOCUMENT_COUNT = 10;
    constexpr qsizetype MAX_RECENT_FILES = 10;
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
    QPointer<AppUI::WebController> WEB_CONTROLLER;

    QString documentName(const UI::DocumentID documentId) {
        return QStringLiteral("Web Document %1").arg(documentId, DOCUMENT_ID_WIDTH,
                                                       DOCUMENT_ID_BASE, QLatin1Char('0'));
    }

    QString documentPath(const UI::DocumentID documentId) {
        return QStringLiteral("/web/documents/Document_%1.ourp")
            .arg(documentId, DOCUMENT_ID_WIDTH, DOCUMENT_ID_BASE, QLatin1Char('0'));
    }
}

extern "C" EMSCRIPTEN_KEEPALIVE void ourpaint_restore_document(
    const int documentId, const char *path, const char *name,
    const unsigned char *contents, const int length) {
    if (!WEB_CONTROLLER || documentId <= 0 || !path || !name || length < 0 ||
        (length > 0 && !contents)) {
        return;
    }
    WEB_CONTROLLER->restoreStoredDocument(
        static_cast<UI::DocumentID>(documentId), QString::fromUtf8(path),
        QString::fromUtf8(name), QByteArray(reinterpret_cast<const char *>(contents), length));
}

AppUI::WebController::WebController() : QObject(nullptr), uiManager_() {
    WEB_CONTROLLER = this;
    connect(&uiManager_, &UI::UIManager::actionRequested,
            this, &WebController::handleActionRequest);
    connect(&uiManager_, &UI::UIManager::documentDownloadConfirmed,
            this, &WebController::handleDownloadConfirmed);
    connect(&uiManager_, &UI::UIManager::recentFilesHovered, this, [this]() {
        uiManager_.setRecentFiles(recentFilePaths_);
    });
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
    loadBrowserDocuments();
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
    documentContents_.insert(documentId, {});
    persistDocument(document);
    addRecentFile(document.path);
    uiManager_.createDocumentTab(document);
    refreshStartPageDocuments();
}

void AppUI::WebController::importDocument(const QString& fileName, const QByteArray& contents) {
    const QString safeName = QFileInfo(fileName).fileName().trimmed();
    if (safeName.isEmpty() || safeName.contains(QChar::Null)) {
        return;
    }
    const UI::DocumentID documentId = nextDocumentId_++;
    const UI::DocumentInfo document{documentId, documentPath(documentId), safeName, std::nullopt};
    documents_.append(document);
    documentContents_.insert(documentId, contents);
    persistDocument(document);
    addRecentFile(document.path);
    uiManager_.createDocumentTab(document);
    uiManager_.showDocument(document);
    refreshStartPageDocuments();
}

void AppUI::WebController::restoreStoredDocument(const UI::DocumentID documentId,
                                                 const QString& path, const QString& name,
                                                 const QByteArray& contents) {
    if (documentId == 0 || path.trimmed().isEmpty() || name.trimmed().isEmpty() ||
        path.contains(QChar::Null) || name.contains(QChar::Null)) {
        return;
    }
    const auto existing = std::find_if(documents_.begin(), documents_.end(),
                                       [&path](const UI::DocumentInfo& document) {
        return document.path == path;
    });
    if (existing != documents_.end()) {
        existing->name = name;
        documentContents_.insert(existing->id, contents);
        uiManager_.updateDocumentTabInfo(*existing);
        uiManager_.renameStartPageDocument(path, name);
        return;
    }

    documents_.append({documentId, path, name, std::nullopt});
    documentContents_.insert(documentId, contents);
    nextDocumentId_ = qMax(nextDocumentId_, documentId + 1);
    uiManager_.createDocumentTab(documents_.last());
    addRecentFile(path);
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
    addRecentFile(document->path);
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
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::DownloadDocument, true);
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
    const QString deletedPath = document->path;
    documents_.erase(document);
    documentContents_.remove(documentId);
    const QByteArray encodedPath = deletedPath.toUtf8();
    removeBrowserDocument(encodedPath.constData());
    recentFilePaths_.removeAll(deletedPath);
    uiManager_.setRecentFiles(recentFilePaths_);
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
    persistDocument(*document);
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
    case UI::ActionId::OpenScriptFile:
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            emit scriptFileOpenRequested(*path);
        }
        return;
    case UI::ActionId::OpenDocumentFile:
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            const auto document = std::find_if(documents_.cbegin(), documents_.cend(),
                                               [path](const UI::DocumentInfo& candidate) {
                return candidate.path == *path;
            });
            if (document != documents_.cend()) {
                openDocument(document->id);
                return;
            }

            QFile file(*path);
            if (!file.open(QIODevice::ReadOnly)) {
                UI::ApplicationLogger::write(UI::LogLevel::Warning, UI::LogCategory::Documents,
                                             this, QStringLiteral("Could not open the selected project file."));
                return;
            }
            const QByteArray contents = file.readAll();
            if (file.error() != QFile::NoError) {
                UI::ApplicationLogger::write(UI::LogLevel::Warning, UI::LogCategory::Documents,
                                             this, QStringLiteral("Could not read the selected project file."));
                return;
            }
            importDocument(QFileInfo(*path).fileName(), contents);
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
        UI::DocumentID documentId = activeDocumentId_;
        if (const auto *requestedDocumentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentId = *requestedDocumentId;
        }
        const auto document = findDocument(documentId);
        if (document != documents_.cend()) {
            persistDocument(*document);
        }
        return;
    }
    case UI::ActionId::SaveAllDocuments:
        for (const UI::DocumentInfo& document : std::as_const(documents_)) {
            persistDocument(document);
        }
        return;
    case UI::ActionId::DownloadDocument: {
        UI::DocumentID documentId = activeDocumentId_;
        if (const auto *path = std::get_if<QString>(&request.payload)) {
            UI::DocumentInfo *document = findDocumentByPath(*path);
            documentId = document ? document->id : 0;
        } else if (const auto *requestedDocumentId = std::get_if<UI::DocumentID>(&request.payload)) {
            documentId = *requestedDocumentId;
        }
        const auto document = findDocument(documentId);
        if (document != documents_.cend()) {
            uiManager_.showDownloadDialog(*document);
        }
        return;
    }
    case UI::ActionId::DownloadAllDocuments:
        downloadAllDocuments();
        return;
    default:
        return;
    }
}

void AppUI::WebController::handleActiveDocumentChanged(const UI::DocumentID documentId) {
    activeDocumentId_ = documentId;
    const bool available = documentId != 0 && findDocument(documentId) != documents_.cend() &&
                           !detachedDocumentIds_.contains(documentId);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::SaveDocument, available);
    uiManager_.setDocumentActionEnabled(documentId, UI::ActionId::DownloadDocument, available);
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
    persistDocument(*document);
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
    uiManager_.setRecentFiles(recentFilePaths_);
    uiManager_.setActionEnabled(UI::ActionId::SaveAllDocuments, !documents_.isEmpty());
    uiManager_.setActionEnabled(UI::ActionId::DownloadAllDocuments, !documents_.isEmpty());
}

void AppUI::WebController::handleDownloadConfirmed(const UI::DocumentID documentId) {
    downloadDocument(documentId);
}

void AppUI::WebController::downloadDocument(const UI::DocumentID documentId) {
    const auto document = findDocument(documentId);
    if (document == documents_.cend()) {
        return;
    }
    const QByteArray contents = documentContents_.value(documentId);
    const QString fileName = QFileInfo(document->name).fileName();
    const QByteArray encodedName = (fileName.isEmpty() ? QStringLiteral("OurPaint.ourp") : fileName).toUtf8();
    if (contents.size() > std::numeric_limits<int>::max()) {
        return;
    }
    persistDocument(*document);
    downloadBrowserDocument(encodedName.constData(),
                            reinterpret_cast<const unsigned char *>(contents.constData()),
                            static_cast<int>(contents.size()));
}

void AppUI::WebController::downloadAllDocuments() {
    for (const UI::DocumentInfo& document : std::as_const(documents_)) {
        downloadDocument(document.id);
    }
}

void AppUI::WebController::addRecentFile(const QString& path) {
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

void AppUI::WebController::persistDocument(const UI::DocumentInfo& document) {
    const QByteArray encodedPath = document.path.toUtf8();
    const QByteArray encodedName = document.name.toUtf8();
    const QByteArray contents = documentContents_.value(document.id);
    if (contents.size() > std::numeric_limits<int>::max()) {
        return;
    }
    persistBrowserDocument(static_cast<int>(document.id), encodedPath.constData(),
                           encodedName.constData(),
                           reinterpret_cast<const unsigned char *>(contents.constData()),
                           static_cast<int>(contents.size()));
}

UI::DocumentInfo *AppUI::WebController::findDocumentByPath(const QString& path) {
    const auto document = std::find_if(documents_.begin(), documents_.end(),
                                       [&path](const UI::DocumentInfo& candidate) {
        return candidate.path == path;
    });
    return document == documents_.end() ? nullptr : &*document;
}
