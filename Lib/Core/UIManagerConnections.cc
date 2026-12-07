#include "UIManager.h"
#include "DocumentRegistry.h"

#include "MainWindow.h"
#include "FramelessWindow.h"
#include "StartPage.h"
#include "FilesListWidget.h"
#include "EditorPage.h"
#include "BaseEditorPage.h"
#include "TabBar.h"
#include "TopBarEditor.h"
#include "SettingsWidget.h"
#include "CommandConsole.h"
#include <QFileInfo>

#include "App/RenderEngine.h"


void UI::UIManager::connectMainWindowSignals() {
    connect(mainWindow_, &FramelessWindow::saveRequested,
            this, [this]() {
                emit saveDocumentTriggered(mainWindow_->getActiveTabId());
            });

    connect(mainWindow_, &FramelessWindow::saveAllRequested,
            this, &UIManager::saveAllDocumentsTriggered);

    connect(mainWindow_, &MainWindow::closeApplicationTriggered,
            this, [this]() {
                if (shuttingDown_) {
                    return;
                }

                shutdownFloatingWindows();
                emit windowClosed();
            });

    connect(mainWindow_, &MainWindow::createFileFromTabTriggered,
            this, &UIManager::createFileTriggered);

    connect(mainWindow_, &MainWindow::createFileFromMenuTriggered,
            this, [this]() {
                emit createFileTriggered(QString());
            });

    connect(mainWindow_, &MainWindow::openFileTriggered,
            this, &UIManager::openFileTriggered);

    connect(mainWindow_, &MainWindow::activeTabTriggered,
            this, &UIManager::activeDocumentTriggered);

    connect(mainWindow_, &MainWindow::closeTabTriggered,
            this, &UIManager::closeDocumentRequested);

    connect(mainWindow_, &MainWindow::deleteTabTriggered,
            this, &UIManager::deleteDocumentRequested);

    connect(mainWindow_, &MainWindow::renameTabTriggered,
            this, &UIManager::renameDocumentRequested);

    connect(mainWindow_, &MainWindow::primitiveToolTriggered,
            this, &UIManager::primitiveTriggered);

    connect(mainWindow_, &MainWindow::constraintToolTriggered,
            this, &UIManager::constraintTriggered);

    connect(mainWindow_, &MainWindow::toolTriggered,
            this, &UIManager::toolsTriggered);

    connect(mainWindow_, &FramelessWindow::ourpFileDropped,
            this, [this](const QString& path) {
                emit openFileTriggered(QFileInfo(path).absoluteFilePath());
            });

    auto *startPage = mainWindow_->getStartPage();
    auto *editorPage = mainWindow_->getEditorPage();

    if (startPage) {
        if (auto *files = startPage->getFilesListWidget()) {
            connect(files, &FilesListWidget::pressFileTriggered,
                    this, [this](DocumentId id) {
                        emit openFileByIDTriggered(id);
                    });

            connect(files, &FilesListWidget::renameFileRequested,
                    this, &UIManager::renameDocumentRequested);

            connect(files, &FilesListWidget::deleteFileRequested,
                    this, &UIManager::deleteDocumentRequested);
        }

        connect(startPage, &StartPage::createFileRequested,
                this, [this]() {
                    emit createFileTriggered(QString());
                });
    }

    if (!editorPage) {
        return;
    }

    connect(editorPage, &EditorPage::scriptTriggered,
            this, &UIManager::scriptTriggered);

    if (auto *tabs = editorPage->getTabBar()) {
        connect(tabs, &TabBar::openLightEditorWindowTriggered,
                this, [this](DocumentId id) {
                    emit lightEditorRequested(id);
                });
    }

    connect(editorPage, &EditorPage::returnToStartPageTriggered,
            this, &UIManager::showStartWindow);

    if (auto *top = editorPage->getTopBar()) {
        connect(top, &TopBarEditor::projectTriggered,
                this, [this](projectMenuType action) {
                    if (action == projectMenuType::saveFile) {
                        emit saveDocumentTriggered(mainWindow_->getActiveTabId());
                    } else if (action == projectMenuType::saveAll) {
                        emit saveAllDocumentsTriggered();
                    }
                });

        if (mainWindow_) {
            connectSettingsWidget(mainWindow_->getSettingsWidget());
        }
    }

    auto *page = qobject_cast<BaseEditorPage*>(editorPage);

    if (!page) {
        return;
    }

    if (auto *console = page->getCommandConsole()) {
        connect(console, &CommandConsole::sentCommandTriggered,
                this, [this, page](const QString& command) {
                    const qint64 id = page->activeID();

                    if (id != -1) {
                        emit sentCommandTriggered(id, command);
                    }
                });
    }
}


void UI::UIManager::connectSettingsWidget(const SettingsWidget *widget) const {
    if (!widget) {
        return;
    }

    connect(widget, &SettingsWidget::settingsChanged,
            this, &UIManager::settingsChanged, Qt::UniqueConnection);
}
