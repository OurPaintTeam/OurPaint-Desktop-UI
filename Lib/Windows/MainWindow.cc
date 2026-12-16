#include "MainWindow.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"
#include "../Actions/ActionSystem.h"
#include "../Localization/TranslationManager.h"
#include "../Localization/LocalizationTypes.h"
#include "../Pages/EditorPage.h"
#include "../Pages/StartPage.h"
#include "../Widgets/NotificationToast.h"

#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QOpenGLWidget>
#include <QStandardPaths>
#include <QResizeEvent>

#include <utility>

UI::MainWindow::MainWindow(QWidget *parent)
    : BaseWindow(WidgetName::MainWindow, TextId::ApplicationName, parent),
      actions_(new ActionSystem(this, this)), startPage_(new StartPage(*actions_, this)),
      editorPage_(new EditorPage(*actions_, this)) {
    addPage(startPage_);
    addPage(editorPage_);
    connect(this, &BaseWindow::projectFileDropped, this, [this](const QString& path) {
        dispatchAction({ActionId::OpenDocumentFile, path});
    });
    connect(actions_, &ActionSystem::actionRequested, this, &MainWindow::routeAction);
    connect(editorPage_, &EditorPage::activeDocumentChanged, this, &MainWindow::activeDocumentChanged);
    connect(editorPage_, &EditorPage::documentTabsEmpty, this, &MainWindow::showStartPage);
}

void UI::MainWindow::dispatchAction(ActionRequest request) {
    actions_->dispatch(std::move(request));
}

void UI::MainWindow::routeAction(const ActionRequest& request) {
    if (isPageCurrent(editorPage_)) {
        if (editorPage_->handleLocalAction(request)) {
            return;
        }
    } else if (request.id == ActionId::ActivateSketchAction || request.id == ActionId::SaveDocument ||
               request.id == ActionId::Undo || request.id == ActionId::Redo ||
               isExportAction(request.id)) {
        return;
    }
    const bool project = request.id == ActionId::OpenDocumentFile;
    if ((!project && request.id != ActionId::OpenScriptFile) ||
        !std::holds_alternative<std::monostate>(request.payload)) {
        emit actionRequested(request);
        return;
    }
    QString directory = project ? projectsDirectory_ : scriptsDirectory_;
    if (directory.isEmpty() || !QDir(directory).exists()) {
        directory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
        if (directory.isEmpty() || !QDir(directory).exists()) {
            directory = QDir::homePath();
        }
    }
    const auto title = project ? TextId::OpenProjectTitle : TextId::OpenScriptTitle;
    const auto filter = project ? TextId::ProjectFileFilter : TextId::ScriptFileFilter;
    const QString selectedPath = QFileDialog::getOpenFileName(
        this, TranslationManager::translatedText(title), directory,
        TranslationManager::translatedText(filter));
    if (!selectedPath.isEmpty()) {
        emit actionRequested({request.id, selectedPath});
    }
}

void UI::MainWindow::showStartPage() {
    setCurrentPage(startPage_);
    emit startPageShown();
    present();
}

void UI::MainWindow::showEditorPage() {
    setCurrentPage(editorPage_);
    present();
}

void UI::MainWindow::setStartPageDocuments(const QVector<DocumentInfo>& documents) {
    startPage_->setDocuments(documents);
}

void UI::MainWindow::renameStartPageDocument(const DocumentID documentId, const QString& newName) {
    startPage_->renameDocument(documentId, newName);
}

void UI::MainWindow::showDocument(const DocumentInfo& document) {
    editorPage_->openDocument(document);
    setCurrentPage(editorPage_);
    present();
}

void UI::MainWindow::createDocumentTab(const DocumentInfo& document) {
    editorPage_->createDocumentTab(document);
    setCurrentPage(editorPage_);
    present();
}

void UI::MainWindow::updateDocumentTabInfo(const DocumentInfo& document) {
    editorPage_->updateDocumentTabInfo(document);
}

void UI::MainWindow::renameDocumentTab(const DocumentID documentId, const QString& newName) {
    editorPage_->renameDocumentTab(documentId, newName);
}

void UI::MainWindow::closeDocumentTab(const DocumentID documentId) {
    editorPage_->closeDocumentTab(documentId);
}

void UI::MainWindow::setConstraintButtonsVisible(const QVector<ConstraintType>& constraints,
                                                 const bool visible) {
    editorPage_->setConstraintButtonsVisible(constraints, visible);
}

void UI::MainWindow::setToolButtonsHighlighted(const QVector<SketchAction>& actions,
                                              const bool highlighted) {
    editorPage_->setToolButtonsHighlighted(actions, highlighted);
}

void UI::MainWindow::setSettings(const SettingsData& settings) {
    editorPage_->setSettings(settings);
    projectsDirectory_ = settings.defaultProjectsDirectory();
    scriptsDirectory_ = settings.defaultScriptsDirectory();
}

void UI::MainWindow::setMainEditorRender(QOpenGLWidget *renderWidget) {
    editorPage_->setQOpenGLRender(renderWidget);
}

void UI::MainWindow::clearMainEditorRender() {
    editorPage_->clearRender();
}

void UI::MainWindow::setMainEditorWindowRender(QWindow *renderWindow) {
    editorPage_->setQWindowRender(renderWindow);
}

void UI::MainWindow::setDofValue(const quint64 value) {
    editorPage_->setDofValue(value);
}

void UI::MainWindow::showNotification(const QString& message, const NotificationSeverity severity) {
    if (message.trimmed().isEmpty() || message.contains(QChar::Null)) {
        return;
    }
    if (!notificationToast_) {
        notificationToast_ = new NotificationToast(message, severity, this);
    } else {
        notificationToast_->setMessage(message, severity);
    }
    positionNotification();
    notificationToast_->show();
    notificationToast_->raise();
}

void UI::MainWindow::hideNotification() {
    if (!notificationToast_) {
        return;
    }
    notificationToast_->hide();
    notificationToast_->deleteLater();
    notificationToast_.clear();
}

void UI::MainWindow::setDocumentActionEnabled(const DocumentID documentId,
                                              const ActionId actionId,
                                              const bool enabled) {
    if (editorPage_->activeDocumentId() == documentId) {
        actions_->setEnabled(actionId, enabled);
    }
}

void UI::MainWindow::approveClose() {
    closeApproved_ = true;
    close();
}

void UI::MainWindow::resizeEvent(QResizeEvent *event) {
    BaseWindow::resizeEvent(event);
    positionNotification();
}

void UI::MainWindow::positionNotification() {
    if (!notificationToast_) {
        return;
    }
    notificationToast_->move(width() - notificationToast_->width() - Metrics::NOTIFICATION_CORNER_MARGIN,
                              height() - notificationToast_->height() - Metrics::NOTIFICATION_CORNER_MARGIN);
}

void UI::MainWindow::closeEvent(QCloseEvent *event) {
    if (!closeApproved_) {
        event->ignore();
        emit closeRequested();
        return;
    }
    closeApproved_ = false;
    const bool closingEditorPage = isPageCurrent(editorPage_);
    BaseWindow::closeEvent(event);
    if (closingEditorPage && event->isAccepted()) {
        emit editorWindowClosed();
    }
}
