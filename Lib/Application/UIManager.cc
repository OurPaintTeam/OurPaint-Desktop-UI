#include "UIManager.h"

#include "../Actions/ActionCatalog.h"
#include "../Controls/WidgetName.h"
#include "../Localization/TranslationManager.h"
#ifdef OURPAINT_WASM
#include "../Widgets/Panels/DownloadConfirmationPanel.h"
#include <utility>
#else
#include "../Widgets/Panels/DocumentConfirmationPanel.h"
#include "../Widgets/Panels/UnsavedChangesPanel.h"
#endif
#include "../Widgets/Panels/ParameterInputPanel.h"
#ifndef OURPAINT_WASM
#include "../Windows/LightEditorWindow.h"
#endif
#include "../Windows/MainWindow.h"

UI::UIManager::UIManager() : mainWindow_(std::make_unique<MainWindow>()) {
    assignObjectName(*this, QStringLiteral("ui.manager"));
#ifdef OURPAINT_WASM
    connect(mainWindow_.get(), &MainWindow::documentFileOpenRequested,
            this, &UIManager::documentFileOpenRequested);
    connect(mainWindow_.get(), &MainWindow::scriptFileOpenRequested,
            this, &UIManager::scriptFileOpenRequested);
    connect(mainWindow_.get(), &MainWindow::actionRequested, this, [this](ActionRequest request) {
        if (request.id == ActionId::DownloadDocument &&
            std::holds_alternative<std::monostate>(request.payload)) {
            request.payload = mainWindow_->activeDocumentId();
        }
        if (!confirmDownload(request)) {
            emit actionRequested(std::move(request));
        }
    });
#else
    connect(mainWindow_.get(), &MainWindow::actionRequested,
            this, &UIManager::actionRequested);
#endif
    connect(mainWindow_.get(), &MainWindow::startPageShown, this, &UIManager::startPageShown);
    connect(mainWindow_.get(), &MainWindow::activeDocumentChanged, this, &UIManager::activeDocumentChanged);
    connect(mainWindow_.get(), &MainWindow::editorWindowClosed, this, &UIManager::editorWindowClosed);
    connect(mainWindow_.get(), &MainWindow::notificationPresentationReady,
            this, &UIManager::notificationPresentationReady);
    connect(mainWindow_.get(), &MainWindow::closeRequested,
            this, &UIManager::applicationCloseRequested);
}

UI::UIManager::~UIManager() {
#ifndef OURPAINT_WASM
    const auto windows = lightEditorWindows_.values();
    for (const auto& window : windows) {
        delete window.data();
    }
#endif
}

void UI::UIManager::showStartPage() {
    mainWindow_->showStartPage();
}

void UI::UIManager::showEditorPage() {
    mainWindow_->showEditorPage();
}

bool UI::UIManager::activateDocumentTab(const DocumentID documentId) {
    return mainWindow_->activateDocumentTab(documentId);
}

void UI::UIManager::setStartPageDocuments(const QVector<DocumentFileInfo>& documents) {
    mainWindow_->setStartPageDocuments(documents);
}

#ifdef OURPAINT_WASM
void UI::UIManager::renameStartPageDocument(const DocumentID documentId, const QString& newName) {
    mainWindow_->renameStartPageDocument(documentId, newName);
}
#else
void UI::UIManager::renameStartPageDocument(const QString& path, const QString& newName) {
    mainWindow_->renameStartPageDocument(path, newName);
}
#endif

void UI::UIManager::showDocument(const DocumentInfo& document) {
    mainWindow_->showDocument(document);
}

void UI::UIManager::createDocumentTab(const DocumentInfo& document) {
    mainWindow_->createDocumentTab(document);
}

void UI::UIManager::updateDocumentTabInfo(const DocumentInfo& document) {
    mainWindow_->updateDocumentTabInfo(document);
}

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
    mainWindow_->closeDocumentTab(documentId);
}

void UI::UIManager::setConstraintButtonsVisible(QVector<ConstraintType> constraints,
                                                const bool visible) {
    mainWindow_->setConstraintButtonsVisible(constraints, visible);
}

void UI::UIManager::setToolButtonsHighlighted(QVector<SketchAction> actions,
                                              const bool highlighted) {
    mainWindow_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::UIManager::setActionEnabled(const ActionId actionId, const bool enabled) {
    mainWindow_->setActionEnabled(actionId, enabled);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_) {
        if (window && !window->isClosing()) {
            window->setDocumentActionEnabled(actionId, enabled);
        }
    }
#endif
}

void UI::UIManager::setActionActive(const ActionId actionId, const bool active) {
    mainWindow_->setActionActive(actionId, active);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_) {
        if (window && !window->isClosing()) {
            window->setDocumentActionActive(actionId, active);
        }
    }
#endif
}

void UI::UIManager::setActionVisible(const ActionId actionId, const bool visible) {
    mainWindow_->setActionVisible(actionId, visible);
#ifndef OURPAINT_WASM
    for (const auto& window : lightEditorWindows_) {
        if (window && !window->isClosing()) {
            window->setDocumentActionVisible(actionId, visible);
        }
    }
#endif
}

void UI::UIManager::setMenuEnabled(const ActionId menuAction, const bool enabled) {
    mainWindow_->setMenuEnabled(menuAction, enabled);
}

void UI::UIManager::setMenuVisible(const ActionId menuAction, const bool visible) {
    mainWindow_->setMenuVisible(menuAction, visible);
}

void UI::UIManager::setEditorPanelVisible(const EditorPanel panel, const bool visible) {
    mainWindow_->setEditorPanelVisible(panel, visible);
}

void UI::UIManager::setDocumentTabCreationEnabled(const bool enabled) {
    mainWindow_->setDocumentTabCreationEnabled(enabled);
}

void UI::UIManager::setDocumentTabCreationVisible(const bool visible) {
    mainWindow_->setDocumentTabCreationVisible(visible);
}

void UI::UIManager::setSketchActionsEnabled(QVector<SketchAction> actions,
                                            const bool enabled) {
    mainWindow_->setSketchActionsEnabled(actions, enabled);
}

void UI::UIManager::setSketchActionsVisible(QVector<SketchAction> actions,
                                            const bool visible) {
    mainWindow_->setSketchActionsVisible(actions, visible);
}

void UI::UIManager::setSketchActionsActive(QVector<SketchAction> actions,
                                           const bool active) {
    mainWindow_->setSketchActionsActive(actions, active);
}

void UI::UIManager::setToolNavigationButtonEnabled(const ToolStackPage page,
                                                   const bool enabled) {
    mainWindow_->setToolNavigationButtonEnabled(page, enabled);
}

void UI::UIManager::setToolNavigationButtonVisible(const ToolStackPage page,
                                                   const bool visible) {
    mainWindow_->setToolNavigationButtonVisible(page, visible);
}

void UI::UIManager::setToolNavigationPage(const ToolStackPage page) {
    mainWindow_->setToolNavigationPage(page);
}

void UI::UIManager::setSettings(const SettingsData& settings) {
    mainWindow_->setSettings(settings);
}

void UI::UIManager::clearMainEditorRender() {
    mainWindow_->clearMainEditorRender();
}

void UI::UIManager::setMainEditorWindowRender(QWindow *renderWindow) {
    mainWindow_->setMainEditorWindowRender(renderWindow);
}

void UI::UIManager::setMainEditorDofValue(const quint64 value) {
    mainWindow_->setDofValue(value);
}

#ifndef OURPAINT_WASM
void UI::UIManager::setLightEditorDofValue(const DocumentID documentId, const quint64 value) {
    const auto window = lightEditorWindows_.value(documentId);
    if (window && !window->isClosing()) {
        window->setDofValue(value);
    }
}
#endif

bool UI::UIManager::activateExistingModal() {
    if (!activeModal_ || !activeModal_->isVisible()) {
        return false;
    }
    activeModal_->present();
    return true;
}

#ifndef OURPAINT_WASM
bool UI::UIManager::showSavePathDialog(const DocumentInfo& document, const QString& suggestedPath,
                                       const QString& validationError) {
    if (document.id == 0 || activateExistingModal()) {
        return false;
    }
    QWidget *owner = mainWindow_.get();
    const auto light = lightEditorWindows_.value(document.id);
    if (light && !light->isClosing()) {
        owner = light;
    }
    const DocumentInfo target{document.id,
                              suggestedPath.isEmpty() ? document.path : suggestedPath,
                              document.name};
    auto *panel = new DocumentConfirmationPanel(DocumentConfirmationPanel::Operation::SavePath,
                                                target, owner);
    if (!validationError.isEmpty()) {
        panel->setValidationError(validationError);
    }
    activeModal_ = panel;
    connect(panel, &DocumentConfirmationPanel::confirmed, this,
            [this](const DocumentID documentId, const QString& path) {
                activeModal_.clear();
                emit savePathSelected(documentId, path);
            });
    connect(panel, &DocumentConfirmationPanel::cancelled, this,
            [this](const DocumentID documentId) {
                activeModal_.clear();
                emit unsavedChangesChoice(documentId, UnsavedChangesChoice::Cancel);
            });
    connect(panel, &DocumentConfirmationPanel::discarded, this,
            [this](const DocumentID documentId) {
                activeModal_.clear();
                emit unsavedChangesChoice(documentId, UnsavedChangesChoice::Discard);
            });
    panel->present();
    return true;
}

bool UI::UIManager::showUnsavedChanges(const DocumentInfo& document) {
    if (document.id == 0 || activateExistingModal()) {
        return false;
    }
    QWidget *owner = mainWindow_.get();
    const auto light = lightEditorWindows_.value(document.id);
    if (light && !light->isClosing()) {
        owner = light;
    }
    auto *panel = new UnsavedChangesPanel(document, owner);
    activeModal_ = panel;
    connect(panel, &UnsavedChangesPanel::choiceMade, this,
            [this](const DocumentID documentId, const UnsavedChangesChoice choice) {
                activeModal_.clear();
                emit unsavedChangesChoice(documentId, choice);
            });
    panel->present();
    return true;
}
#endif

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
    for (const auto& window : lightEditorWindows_) {
        if (window && !window->isClosing()) {
            window->approveClose();
        }
    }
#endif
    mainWindow_->approveClose();
}

#ifdef OURPAINT_WASM
bool UI::UIManager::confirmDownload(const ActionRequest& request) {
    const bool all = request.id == ActionId::DownloadAllDocuments;
    if (!all && request.id != ActionId::DownloadDocument) {
        return false;
    }
    if (!all) {
        const auto *id = std::get_if<DocumentID>(&request.payload);
        if (!id || *id == 0) {
            return true;
        }
    }
    if (!activateExistingModal()) {
        auto *panel = new DownloadConfirmationPanel(all, mainWindow_.get());
        activeModal_ = panel;
        connect(panel, &DownloadConfirmationPanel::confirmed, this,
                [this, request]() {
                    activeModal_.clear();
                    emit actionRequested(request);
                }, Qt::SingleShotConnection);
        panel->present();
    }
    return true;
}
#endif

void UI::UIManager::showParameterInput(const DocumentID documentId, const ConstraintType constraint) {
    if (documentId == 0 || !isValidSketchAction(constraint) || activateExistingModal()) {
        return;
    }
    QWidget *owner = mainWindow_.get();
#ifndef OURPAINT_WASM
    const auto light = lightEditorWindows_.value(documentId);
    if (light && !light->isClosing()) {
        owner = light;
    }
#endif
    auto *panel = new ParameterInputPanel(documentId, constraint, owner);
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

bool UI::UIManager::isNotificationPresentationReady() const {
    return mainWindow_ && mainWindow_->isNotificationPresentationReady();
}

void UI::UIManager::setDocumentActionEnabled(const DocumentID documentId,
                                             const ActionId actionId,
                                             const bool enabled) {
    if (mainWindow_) {
        mainWindow_->setDocumentActionEnabled(documentId, actionId, enabled);
    }
#ifndef OURPAINT_WASM
    const auto lightEditor = lightEditorWindows_.value(documentId);
    if (lightEditor && !lightEditor->isClosing()) {
        lightEditor->setDocumentActionEnabled(actionId, enabled);
    }
#endif
}

void UI::UIManager::setUndoRedoEnabled(const DocumentID documentId,
                                       const bool canUndo,
                                       const bool canRedo) {
    setDocumentActionEnabled(documentId, ActionId::Undo, canUndo);
    setDocumentActionEnabled(documentId, ActionId::Redo, canRedo);
}

#ifndef OURPAINT_WASM
void UI::UIManager::createAndShowLightEditorWindowWithRenderWindow(const DocumentInfo& document,
                                                                  QWindow *renderWindow) {
    if (auto *window = ensureLightEditorWindow(document)) {
        window->setQWindowRender(renderWindow);
        window->present();
    }
}

UI::LightEditorWindow *UI::UIManager::ensureLightEditorWindow(const DocumentInfo& document) {
    const DocumentID documentId = document.id;
    if (documentId == 0) {
        return nullptr;
    }
    auto window = lightEditorWindows_.value(documentId);
    if (!window || window->isClosing()) {
        window = new LightEditorWindow(document);
        window->setAttribute(Qt::WA_DeleteOnClose);
        lightEditorWindows_.insert(documentId, window);
        connect(window, &BaseWindow::projectFileDropped, this, [this](const QString& path) {
            mainWindow_->dispatchAction({ActionId::OpenDocumentFile, path});
        });
        connect(window, &LightEditorWindow::actionRequested, this,
                [this, documentId](ActionRequest request) {
                    if ((request.id == ActionId::OpenDocumentFile ||
                         request.id == ActionId::OpenScriptFile) &&
                        std::holds_alternative<std::monostate>(request.payload)) {
                        mainWindow_->dispatchAction(request);
                        return;
                    }
                    if (request.id == ActionId::ActivateSketchAction) {
                        if (const auto *action = std::get_if<SketchAction>(&request.payload)) {
                            request.payload = DocumentSketchPayload{documentId, *action};
                        }
                    } else if (isExportAction(request.id) && std::holds_alternative<std::monostate>(request.payload)) {
                        request.payload = documentId;
                    } else if ((
                                request.id == ActionId::SaveDocument ||
                                request.id == ActionId::Undo || request.id == ActionId::Redo ||
                                request.id == ActionId::ReturnDocumentToMain) &&
                               std::holds_alternative<std::monostate>(request.payload)) {
                        request.payload = documentId;
                    }
                    emit actionRequested(request);
                });
        connect(window, &LightEditorWindow::closedRequested, this, &UIManager::lightEditorClosed);
        connect(window, &LightEditorWindow::closeRequested,
                this, &UIManager::lightEditorCloseRequested);
        connect(window, &QObject::destroyed, this, [this, documentId]() {
            // A replacement may already exist while the previous window awaits deferred deletion.
            if (lightEditorWindows_.value(documentId).isNull()) {
                lightEditorWindows_.remove(documentId);
            }
        });
    }
    return window.data();
}

void UI::UIManager::closeLightEditorWindow(const DocumentID documentId) {
    const auto window = lightEditorWindows_.value(documentId);
    if (window && !window->isClosing()) {
        window->approveClose();
    }
}
#endif

bool UI::UIManager::setLanguage(const UiLanguage language) {
    return TranslationManager::instance().setLanguage(language);
}
