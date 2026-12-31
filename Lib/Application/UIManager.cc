#include "UIManager.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaMethod>
#include <QStandardPaths>
#include <QWindow>
#include <memory>
#include <utility>

#include "../Actions/ActionCatalog.h"
#include "../Controls/WidgetName.h"
#include "../Localization/TranslationManager.h"
#include "../Widgets/Panels/DocumentConfirmationPanel.h"
#include "../Widgets/Panels/ParameterInputPanel.h"
#include "../Widgets/Panels/UnsavedChangesPanel.h"
#ifndef OURPAINT_WASM
#include "../Windows/LightEditorWindow.h"
#endif
#include "../Windows/MainWindow.h"

#ifndef OURPAINT_WASM
namespace {
QString saveAsPath(const UI::DocumentInfo& document) {
    if (!document.path.isEmpty()) {
        return document.path;
    }
    const auto suffix = QStringLiteral(".ourp");
    auto name = QFileInfo(QDir::fromNativeSeparators(document.name.trimmed())).fileName();
    while (name.endsWith(suffix, Qt::CaseInsensitive)) {
        name.chop(suffix.size());
    }
    auto directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (directory.isEmpty()) {
        directory = QDir::homePath();
    }
    return QDir(directory).filePath(name + suffix);
}
}  // namespace
#endif

UI::UIManager::UIManager() : mainWindow_(std::make_unique<MainWindow>()) {
    assignObjectName(*this, QStringLiteral("ui.manager"));
    connect(mainWindow_.get(), &MainWindow::actionRequested, this, [this](const ActionRequest& request) {
        if (request.id == ActionId::SaveDocumentAs) {
#ifndef OURPAINT_WASM
            const auto document = mainWindow_->activeDocument();
            if (document.id != 0) {
                presentSavePathDialog(document, saveAsPath(document), {}, true);
            }
#endif
            return;
        }
        emit actionRequested(request);
    });
    connect(mainWindow_.get(), &MainWindow::consoleCommandEntered, this, &UIManager::submitConsoleCommand);
    connect(mainWindow_.get(), &MainWindow::recentFilesHovered, this, &UIManager::recentFilesHovered);
    connect(mainWindow_.get(), &MainWindow::startPageShown, this, &UIManager::startPageShown);
    connect(mainWindow_.get(), &MainWindow::activeDocumentChanged, this, [this](const DocumentID documentId) {
        mainWindow_->setConstructionTreeModel(documentId, constructionTreeModels_.value(documentId).data());
        emit activeDocumentChanged(documentId);
    });
    connect(mainWindow_.get(), &MainWindow::editorWindowClosed, this, &UIManager::editorWindowClosed);
    connect(mainWindow_.get(), &MainWindow::notificationPresentationReady, this, &UIManager::notificationPresentationReady);
    connect(mainWindow_.get(), &MainWindow::closeRequested, this, &UIManager::applicationCloseRequested);
}

UI::UIManager::~UIManager() {
#ifndef OURPAINT_WASM
    const auto windows = lightEditorWindows_.values();
    for (const auto& window : windows) {
        delete window.data();
    }
#endif
}

void UI::UIManager::submitConsoleCommand(const DocumentID documentId, const QString& command) {
    if (documentId == 0 || !isSignalConnected(QMetaMethod::fromSignal(&UIManager::consoleCommandRequested))) {
        const auto reason = documentId == 0 ? TextId::ConsoleNoDocument : TextId::ConsoleUnavailable;
        mainWindow_->finishConsoleSubmission(TranslationManager::translatedText(reason));
        return;
    }
    // The host can switch documents synchronously while handling the command.
    mainWindow_->finishConsoleSubmission();
    emit consoleCommandRequested(documentId, command);
}

void UI::UIManager::showStartPage() { mainWindow_->showStartPage(); }

void UI::UIManager::showEditorPage() { mainWindow_->showEditorPage(); }

bool UI::UIManager::activateDocumentTab(const DocumentID documentId) { return mainWindow_->activateDocumentTab(documentId); }

void UI::UIManager::setStartPageDocuments(const QVector<DocumentFileInfo>& documents) { mainWindow_->setStartPageDocuments(documents); }

void UI::UIManager::setRecentFiles(const QStringList& fullPaths) { mainWindow_->setRecentFiles(fullPaths); }

void UI::UIManager::renameStartPageDocument(const QString& path, const QString& newName) { mainWindow_->renameStartPageDocument(path, newName); }

void UI::UIManager::showDocument(const DocumentInfo& document) { mainWindow_->showDocument(document); }

void UI::UIManager::createDocumentTab(const DocumentInfo& document) { mainWindow_->createDocumentTab(document); }

void UI::UIManager::updateDocumentTabInfo(const DocumentInfo& document) { mainWindow_->updateDocumentTabInfo(document); }

void UI::UIManager::renameDocumentTab(const DocumentID documentId, const QString& newName) {
    mainWindow_->renameDocumentTab(documentId, newName);
#ifndef OURPAINT_WASM
    const auto light = lightEditorWindows_.value(documentId);
    if (light && !light->isClosing()) {
        light->setDocumentName(newName);
    }
#endif
}

void UI::UIManager::closeDocumentTab(const DocumentID documentId) {
    constructionTreeModels_.remove(documentId);
#ifndef OURPAINT_WASM
    if (!lightEditorWindows_.value(documentId)) {
        lightEditorOverrides_.remove(documentId);
    }
#endif
    mainWindow_->closeDocumentTab(documentId);
}

void UI::UIManager::setConstructionTreeModel(const DocumentID documentId, QAbstractItemModel* model) {
    if (documentId == 0) {
        return;
    }
    if (model) {
        constructionTreeModels_.insert(documentId, model);
    } else {
        constructionTreeModels_.remove(documentId);
    }
    mainWindow_->setConstructionTreeModel(documentId, model);
}

void UI::UIManager::setConstraintButtonsVisible(QVector<ConstraintType> constraints, const bool visible) {
    mainWindow_->setConstraintButtonsVisible(constraints, visible);
}

void UI::UIManager::setToolButtonsHighlighted(QVector<SketchAction> actions, const bool highlighted) {
    mainWindow_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::UIManager::setActionEnabled(const ActionId actionId, const bool enabled) {
#ifndef OURPAINT_WASM
    actionDefaults_.insert(actionId, enabled);
    for (auto& values : lightEditorOverrides_) {
        values.remove(actionId);
    }
#endif
    mainWindow_->setActionEnabled(actionId, enabled);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_.values()) {
        if (window && !window->isClosing()) {
            window->setDocumentActionEnabled(actionId, enabled);
        }
    }
#endif
}

void UI::UIManager::setActionActive(const ActionId actionId, const bool active) {
#ifndef OURPAINT_WASM
    actionChecks_.insert(actionId, active);
#endif
    mainWindow_->setActionActive(actionId, active);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_.values()) {
        if (window && !window->isClosing()) {
            window->setDocumentActionActive(actionId, active);
        }
    }
#endif
}

void UI::UIManager::setSnapToolActive(const SnapTool option, const bool active) { mainWindow_->setSnapToolActive(option, active); }

void UI::UIManager::setActionVisible(const ActionId actionId, const bool visible) {
#ifndef OURPAINT_WASM
    actionVisibility_.insert(actionId, visible);
#endif
    mainWindow_->setActionVisible(actionId, visible);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_.values()) {
        if (window && !window->isClosing()) {
            window->setDocumentActionVisible(actionId, visible);
        }
    }
#endif
}

void UI::UIManager::setMenuEnabled(const ActionId menuAction, const bool enabled) { mainWindow_->setMenuEnabled(menuAction, enabled); }

void UI::UIManager::setMenuVisible(const ActionId menuAction, const bool visible) { mainWindow_->setMenuVisible(menuAction, visible); }

void UI::UIManager::setEditorPanelVisible(const EditorPanel panel, const bool visible) { mainWindow_->setEditorPanelVisible(panel, visible); }

void UI::UIManager::setDocumentTabCreationEnabled(const bool enabled) { mainWindow_->setDocumentTabCreationEnabled(enabled); }

void UI::UIManager::setDocumentTabCreationVisible(const bool visible) { mainWindow_->setDocumentTabCreationVisible(visible); }

void UI::UIManager::setSketchActionsEnabled(QVector<SketchAction> actions, const bool enabled) { mainWindow_->setSketchActionsEnabled(actions, enabled); }

void UI::UIManager::setSketchActionsVisible(QVector<SketchAction> actions, const bool visible) { mainWindow_->setSketchActionsVisible(actions, visible); }

void UI::UIManager::setSketchActionsActive(QVector<SketchAction> actions, const bool active) { mainWindow_->setSketchActionsActive(actions, active); }

void UI::UIManager::setToolNavigationButtonEnabled(const ToolStackPage page, const bool enabled) { mainWindow_->setToolNavigationButtonEnabled(page, enabled); }

void UI::UIManager::setToolNavigationButtonVisible(const ToolStackPage page, const bool visible) { mainWindow_->setToolNavigationButtonVisible(page, visible); }

void UI::UIManager::setToolNavigationPage(const ToolStackPage page) { mainWindow_->setToolNavigationPage(page); }

void UI::UIManager::setSettings(const SettingsData& settings) { mainWindow_->setSettings(settings); }

void UI::UIManager::clearMainEditorRender() { mainWindow_->clearMainEditorRender(); }

void UI::UIManager::setMainEditorWindowRender(QWindow* renderWindow) { mainWindow_->setMainEditorWindowRender(renderWindow); }

void UI::UIManager::setMainEditorDofValue(const quint64 value) { mainWindow_->setDofValue(value); }

#ifndef OURPAINT_WASM
void UI::UIManager::setLightEditorDofValue(const DocumentID documentId, const quint64 value) {
    const auto window = lightEditorWindows_.value(documentId);
    if (window && !window->isClosing()) {
        window->setDofValue(value);
    }
}
#endif

QWidget* UI::UIManager::dialogOwner(const DocumentID documentId) const {
    if (documentId == 0) {
        return nullptr;
    }
#ifndef OURPAINT_WASM
    const auto light = lightEditorWindows_.value(documentId);
    if (light && !light->isClosing()) {
        return light.data();
    }
#endif
    return mainWindow_->canHostDialog() ? mainWindow_.get() : nullptr;
}

bool UI::UIManager::activateExistingModal() {
    if (!activeModal_ || !activeModal_->isVisible()) {
        return false;
    }
    activeModal_->present();
    return true;
}

bool UI::UIManager::showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath, const QString& validationError) {
#ifdef OURPAINT_WASM
    static_cast<void>(suggestedPath);
    static_cast<void>(validationError);
    static_cast<void>(document);
    return false;
#else
    return presentSavePathDialog(document, suggestedPath, validationError, false);
#endif
}

#ifndef OURPAINT_WASM
bool UI::UIManager::presentSavePathDialog(const DocumentInfo& document, const QString& suggestedPath, const QString& validationError, bool saveAs) {
    auto* owner = dialogOwner(document.id);
    if (!owner || activateExistingModal()) {
        return false;
    }
    const DocumentInfo target{document.id, suggestedPath.isEmpty() ? document.path : suggestedPath, document.name};
    auto* panel =
        new DocumentConfirmationPanel(saveAs ? DocumentConfirmationPanel::Operation::SaveAs : DocumentConfirmationPanel::Operation::SavePath, target, owner);
    if (!validationError.isEmpty()) {
        panel->setValidationError(validationError);
    }
    activeModal_ = panel;
    connect(panel, &DocumentConfirmationPanel::confirmed, this, [this](const DocumentID documentId, const QString& path) {
        activeModal_.clear();
        emit savePathSelected(documentId, path);
    });
    connect(panel, &DocumentConfirmationPanel::cancelled, this, [this, saveAs](const DocumentID documentId) {
        activeModal_.clear();
        if (!saveAs) {
            emit unsavedChangesChoice(documentId, UnsavedChangesChoice::Cancel);
        }
    });
    connect(panel, &DocumentConfirmationPanel::discarded, this, [this](const DocumentID documentId) {
        activeModal_.clear();
        emit unsavedChangesChoice(documentId, UnsavedChangesChoice::Discard);
    });
    panel->present();
    return true;
}
#endif

bool UI::UIManager::showDownloadDialog(const DocumentInfo& document) {
    auto* owner = dialogOwner(document.id);
    if (!owner || activateExistingModal()) {
        return false;
    }
    auto* panel = new DocumentConfirmationPanel(DocumentConfirmationPanel::Operation::Download, document, owner);
    activeModal_ = panel;
    connect(panel, &DocumentConfirmationPanel::downloadConfirmed, this, [this](const DocumentID documentId) {
        activeModal_.clear();
        emit documentDownloadConfirmed(documentId);
    });
    connect(panel, &DocumentConfirmationPanel::cancelled, this, [this](const DocumentID documentId) {
        activeModal_.clear();
        emit documentDownloadCancelled(documentId);
    });
    panel->present();
    return true;
}

bool UI::UIManager::showUnsavedChanges(const DocumentInfo& document) {
    auto* owner = dialogOwner(document.id);
    if (!owner || activateExistingModal()) {
        return false;
    }
    auto* panel = new UnsavedChangesPanel(document, owner);
    activeModal_ = panel;
    connect(panel, &UnsavedChangesPanel::choiceMade, this, [this](const DocumentID documentId, const UnsavedChangesChoice choice) {
        activeModal_.clear();
        emit unsavedChangesChoice(documentId, choice);
    });
    panel->present();
    return true;
}

#ifndef OURPAINT_WASM
void UI::UIManager::approveLightEditorClose(const DocumentID documentId) {
    const auto window = lightEditorWindows_.value(documentId);
    if (window && !window->isClosing()) {
        window->approveClose();
    }
}
#endif

void UI::UIManager::approveApplicationClose() {
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_.values()) {
        if (window && !window->isClosing()) {
            window->approveClose();
        }
    }
#endif
    mainWindow_->approveClose();
}

void UI::UIManager::showParameterInput(const DocumentID documentId, const ConstraintType constraint) {
    auto* owner = dialogOwner(documentId);
    if (!owner || !isValidSketchAction(constraint) || activateExistingModal()) {
        return;
    }
    auto* panel = new ParameterInputPanel(documentId, constraint, owner);
    activeModal_ = panel;
    connect(panel, &ParameterInputPanel::parameterAccepted, this, &UIManager::parameterAccepted);
    panel->present();
}

void UI::UIManager::showNotification(const QString& message, const NotificationSeverity severity) {
    if (mainWindow_) {
        mainWindow_->showNotification(message, severity);
    }
}

void UI::UIManager::hideNotification() {
    if (mainWindow_) {
        mainWindow_->hideNotification();
    }
}

bool UI::UIManager::isNotificationPresentationReady() const { return mainWindow_ && mainWindow_->isNotificationPresentationReady(); }

void UI::UIManager::setDocumentActionEnabled(const DocumentID documentId, const ActionId actionId, const bool enabled) {
    if (mainWindow_) {
        mainWindow_->setDocumentActionEnabled(documentId, actionId, enabled);
    }
#ifndef OURPAINT_WASM
    if (documentId == 0) {
        return;
    }
    lightEditorOverrides_[documentId].insert(actionId, enabled);
    const auto lightEditor = lightEditorWindows_.value(documentId);
    if (lightEditor && !lightEditor->isClosing()) {
        lightEditor->setDocumentActionEnabled(actionId, enabled);
    }
#endif
}

void UI::UIManager::setUndoRedoEnabled(const DocumentID documentId, const bool canUndo, const bool canRedo) {
    setDocumentActionEnabled(documentId, ActionId::Undo, canUndo);
    setDocumentActionEnabled(documentId, ActionId::Redo, canRedo);
}

void UI::UIManager::setUndoRedoShortcutsEnabled(const bool enabled) {
    undoRedoShortcutsEnabled_ = enabled;
    mainWindow_->setUndoRedoShortcutsEnabled(enabled);
#ifndef OURPAINT_WASM
    for (const auto& window : std::as_const(lightEditorWindows_)) {
        if (window && !window->isClosing()) {
            window->setUndoRedoShortcutsEnabled(enabled);
        }
    }
#endif
}

#ifndef OURPAINT_WASM
void UI::UIManager::createAndShowLightEditorWindowWithRenderWindow(const DocumentInfo& document, QWindow* renderWindow) {
    std::unique_ptr<QWindow> render(renderWindow);
    if (auto* window = ensureLightEditorWindow(document)) {
        window->setQWindowRender(render.release());
        window->present();
    }
}

void UI::UIManager::applyLightEditorActions(LightEditorWindow& window, const DocumentID documentId) const {
    const auto overrides = lightEditorOverrides_.value(documentId);
    for (const auto [id, enabled] : actionDefaults_.asKeyValueRange()) {
        if (!overrides.contains(id)) {
            window.setDocumentActionEnabled(id, enabled);
        }
    }
    for (const auto [id, enabled] : overrides.asKeyValueRange()) {
        window.setDocumentActionEnabled(id, enabled);
    }
    for (const auto [id, active] : actionChecks_.asKeyValueRange()) {
        window.setDocumentActionActive(id, active);
    }
    for (const auto [id, visible] : actionVisibility_.asKeyValueRange()) {
        window.setDocumentActionVisible(id, visible);
    }
}

UI::LightEditorWindow* UI::UIManager::ensureLightEditorWindow(const DocumentInfo& document) {
    const DocumentID documentId = document.id;
    if (documentId == 0) {
        return nullptr;
    }
    auto window = lightEditorWindows_.value(documentId);
    if (!window || window->isClosing()) {
        window = new LightEditorWindow(document);
        applyLightEditorActions(*window, documentId);
        window->setUndoRedoShortcutsEnabled(undoRedoShortcutsEnabled_);
        window->setAttribute(Qt::WA_DeleteOnClose);
        lightEditorWindows_.insert(documentId, window);
        connect(window, &BaseWindow::projectFileDropped, this,
                [this](const QString& path) { mainWindow_->dispatchAction({ActionId::OpenDocumentFile, path}); });
        connect(window, &LightEditorWindow::actionRequested, this,
                [this, documentId](ActionRequest request) { routeLightEditorAction(documentId, std::move(request)); });
        connect(window, &LightEditorWindow::closedRequested, this, [this, documentId, window] {
            // The previous editor can finish fading after a replacement was presented.
            if (window && lightEditorWindows_.value(documentId) == window) {
                emit lightEditorClosed(documentId);
            }
        });
        connect(window, &LightEditorWindow::closeRequested, this, &UIManager::lightEditorCloseRequested);
        connect(window, &QObject::destroyed, this, [this, documentId]() {
            // A replacement may already exist while the previous window awaits deferred deletion.
            if (lightEditorWindows_.value(documentId).isNull()) {
                lightEditorWindows_.remove(documentId);
                if (!mainWindow_->tracksDocument(documentId)) {
                    lightEditorOverrides_.remove(documentId);
                }
            }
        });
    }
    return window.data();
}

void UI::UIManager::routeLightEditorAction(const DocumentID documentId, ActionRequest request) {
    if ((request.id == ActionId::OpenDocumentFile || request.id == ActionId::OpenScriptFile) && std::holds_alternative<std::monostate>(request.payload)) {
        mainWindow_->dispatchAction(request);
        return;
    }
    if (request.id == ActionId::ActivateSketchAction) {
        if (const auto* action = std::get_if<SketchAction>(&request.payload)) {
            request.payload = DocumentSketchPayload{documentId, *action};
        }
    } else if (isExportAction(request.id) && std::holds_alternative<std::monostate>(request.payload)) {
        request.payload = documentId;
    } else if ((request.id == ActionId::SaveDocument || request.id == ActionId::DownloadDocument || request.id == ActionId::Undo ||
                request.id == ActionId::Redo || request.id == ActionId::ReturnDocumentToMain) &&
               std::holds_alternative<std::monostate>(request.payload)) {
        request.payload = documentId;
    }
    emit actionRequested(request);
}

void UI::UIManager::closeLightEditorWindow(const DocumentID documentId) {
    const auto window = lightEditorWindows_.value(documentId);
    if (window && !window->isClosing()) {
        window->approveClose();
    }
}
#endif

bool UI::UIManager::setLanguage(const UiLanguage language) { return TranslationManager::instance().setLanguage(language); }
