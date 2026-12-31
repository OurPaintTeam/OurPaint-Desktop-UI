#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QCommonStyle>
#include <QContextMenuEvent>
#include <QDir>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QGuiApplication>
#include <QHelpEvent>
#include <QIconEngine>
#include <QInputMethodEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMouseEvent>
#include <QMovie>
#include <QOpenGLWindow>
#include <QPainter>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRegularExpression>
#include <QScreen>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSlider>
#include <QStandardPaths>
#include <QStyleOptionMenuItem>
#include <QTest>
#include <QTextDocument>
#include <QTimer>
#include <QToolButton>
#include <QToolTip>
#include <QTreeView>
#include <QVBoxLayout>
#include <QWindow>
#include <QtGui/QKeyEvent>
#include <algorithm>

#include "../Lib/Actions/ActionCatalog.h"
#include "../Lib/Actions/ActionSystem.h"
#include "../Lib/Appearance/AppStyle.h"
#include "../Lib/Appearance/AppTheme.h"
#include "../Lib/Appearance/IconPixmapCache.h"
#include "../Lib/Appearance/Metrics/GeometryMetrics.h"
#include "../Lib/Appearance/Metrics/MenuMetrics.h"
#include "../Lib/Appearance/Metrics/NotificationMetrics.h"
#include "../Lib/Appearance/Metrics/StartPageMetrics.h"
#include "../Lib/Appearance/Metrics/ToolMetrics.h"
#include "../Lib/Appearance/Metrics/WindowMetrics.h"
#include "../Lib/Application/UIManager.h"
#include "../Lib/Controls/ConstraintMenuButton.h"
#include "../Lib/Controls/ObjectName.h"
#include "../Lib/Controls/ToolButton.h"
#include "../Lib/Controls/WidgetName.h"
#include "../Lib/Localization/TranslationManager.h"
#include "../Lib/Menus/FileMenu.h"
#include "../Lib/Menus/RecentFilesMenu.h"
#include "../Lib/Models/ConstructionTreeModel.h"
#include "../Lib/Pages/EditorPage.h"
#include "../Lib/Resources/ResourceInitializer.h"
#include "../Lib/Widgets/Editor/DocumentTabWidget.h"
#include "../Lib/Widgets/Editor/TabPanelWidget.h"
#include "../Lib/Widgets/Editor/TabStripSlide.h"
#include "../Lib/Widgets/NotificationToast.h"
#include "../Lib/Widgets/Panels/ConstraintToolTipPanel.h"
#include "../Lib/Widgets/Panels/SettingsPanel.h"
#include "../Lib/Widgets/ResponsiveToolStrip.h"
#include "../Lib/Widgets/Start/DocumentLoaderWidget.h"
#include "../Lib/Widgets/Start/ProjectListModel.h"
#include "../Lib/Widgets/ToolOverflowPanel.h"
#include "../Lib/Windows/Chrome/ResizeGeometry.h"
#include "../Lib/Windows/FirstFrameWaiter.h"
#include "../Lib/Windows/LightEditorWindow.h"
#include "../Lib/Windows/MainWindow.h"

namespace {
constexpr UI::DocumentID TEST_DOCUMENT_ID = 1;

// Keep the first frame under test control without creating an OpenGL context.
class PendingRenderWindow final : public QOpenGLWindow {
protected:
    bool event(QEvent *event) override {
        const auto type = event->type();
        if (type == QEvent::Resize || type == QEvent::Expose || type == QEvent::UpdateRequest || type == QEvent::Paint) {
            return true;
        }
        return QOpenGLWindow::event(event);
    }
};

#ifdef Q_OS_LINUX
class TestRenderWindow final : public QOpenGLWindow {
protected:
    void paintGL() override {
        QPainter painter(this);
        painter.fillRect(QRect(QPoint(), size()), Qt::cyan);
    }
};
#endif

template <typename Window>
Window *topLevelWindow() {
    const auto windows = QApplication::topLevelWidgets();
    for (auto *window : windows) {
        if (auto *match = qobject_cast<Window *>(window)) {
            return match;
        }
    }
    return nullptr;
}

UI::LightEditorWindow *openNewLightEditor(UI::UIManager &manager, const UI::DocumentInfo &document) {
    const auto existingWindows = QApplication::topLevelWidgets();
    manager.createAndShowLightEditorWindowWithRenderWindow(document, new QWindow);
    for (auto *window : QApplication::topLevelWidgets()) {
        if (!existingWindows.contains(window)) {
            if (auto *editor = qobject_cast<UI::LightEditorWindow *>(window)) {
                return editor;
            }
        }
    }
    return nullptr;
}

void verifyDocumentAction(QSignalSpy &requests, const UI::ActionId action, const UI::DocumentID expectedDocument) {
    QCOMPARE(requests.size(), 1);
    const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
    QCOMPARE(request.id, action);
    const auto *document = std::get_if<UI::DocumentID>(&request.payload);
    QVERIFY(document);
    QCOMPARE(*document, expectedDocument);
}

QTreeView *constructionTree() {
    auto *window = topLevelWindow<UI::MainWindow>();
    return window ? window->findChild<QTreeView *>(UI::objectNameFor(UI::WidgetName::ConstructionTree)) : nullptr;
}

QPlainTextEdit *consoleInput() {
    auto *window = topLevelWindow<UI::MainWindow>();
    return window ? window->findChild<QPlainTextEdit *>(UI::objectNameFor(UI::WidgetName::Console)) : nullptr;
}

void verifyAndCloseDialog(QWidget *owner, const UI::WidgetName name) {
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(dialog);
    QCOMPARE(dialog->objectName(), UI::objectNameFor(name));
    QCOMPARE(dialog->parentWidget(), owner);
    QVERIFY(dialog->close());
}

void clickModalButton(const QString &name) {
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(dialog);
    auto *button = dialog->findChild<QPushButton *>(name);
    QVERIFY(button);
    QTest::mouseClick(button, Qt::LeftButton);
    QTRY_VERIFY(!QApplication::activeModalWidget());
}

void verifyDocumentDialogs(UI::UIManager &manager, const UI::DocumentInfo &document, QWidget *owner) {
    QVERIFY(manager.showSavePathDialog(document));
    verifyAndCloseDialog(owner, UI::WidgetName::DocumentSavePathPanel);
    QVERIFY(manager.showDownloadDialog(document));
    verifyAndCloseDialog(owner, UI::WidgetName::DocumentDownloadPanel);
    QVERIFY(manager.showUnsavedChanges(document));
    verifyAndCloseDialog(owner, UI::WidgetName::UnsavedChangesPanel);
    manager.showParameterInput(document.id, UI::ConstraintType::Distance);
    verifyAndCloseDialog(owner, UI::WidgetName::ParameterInputPanel);
}

void verifyDialogsBlocked(UI::UIManager &manager, const UI::DocumentInfo &document) {
    auto *existing = QApplication::activeModalWidget();
    QVERIFY(!manager.showSavePathDialog(document));
    QVERIFY(!manager.showDownloadDialog(document));
    QVERIFY(!manager.showUnsavedChanges(document));
    manager.showParameterInput(document.id, UI::ConstraintType::Distance);
    QCOMPARE(QApplication::activeModalWidget(), existing);
}
}  // namespace

class MainWindowTests final : public QObject {
    Q_OBJECT

private slots:
    void constructionTreeStartsEmpty();
    void constructionTreeFollowsDocument();
    void constructionTreeReleasesBindings();
    void languageRefreshesBindings();
    void resizeKeepsOppositeEdges();
    void panelVisibilitySharesPlacement();
    void fileSelectionPreservesSuppliedPath();
    void historySurvivesEdits();
    void tooltipPlaybackFollowsVisibility();
    void saveAsUsesActiveTab();
    void escapeRestoresDragSource();
    void projectRowsAreVirtualized();
    void pendingViewShowsStatus();
    void compiledButtonStyles();
    void callbacksAndDocumentText();
    void uiUpdateInvalidation();
    void tabInPlaceReorder();
    void commandsFollowDocument();
    void tabSnapshotLifetime();
    void iconPixmapsAreBounded();
    void lightActionsStartWithHostState();
    void menuIndicatorsReflectState();
    void recentPopupFitsScreen();
    void projectRowActions();
    void tabKeyboard();
    void svgMaskReuse();
    void themedSvgIcons();
    void startPageIsVisibleOnLaunch();
    void frameCompletesWaitOnce();
    void timeoutCompletesWaitOnce();
    void cancelledWaitStaysSilent();
    void destroyedRenderCancelsWait();
    void replacementIgnoresOldFrames();
    void frameBeforePageTransition();
    void returnToStartCancelsWait();
    void replacementRevealsPendingEditor();
    void replacementDiscardsQueuedTimeout();
    void replacementDuringRevealWaitsForNewFrame();
    void readyRenderReleasesWaitWithoutReopening();
    void approvedCloseBlocksNotifications();
    void approvedCloseSurvivesFirstFrame_data();
    void approvedCloseSurvivesFirstFrame();
    void rejectedCloseAllowsFirstFrame();
    void editorShowsDocumentTab();
    void toolShortcutsFollowPage();
    void diameterShortcutFollowsPageAndAvailability();
    void hiddenEditorDisablesToolShortcuts();
    void shortcutSettersPreserveBindings();
    void undoRedoShortcutsAreOptIn();
    void distanceRespectsAvailability();
    void stepSettingsStayIndependent();
    void stepControlsKeepLabelsAndToggles();
    void mainRenderWindowLifetime();
    void lightEditorRenderWindowLifetime();
    void rejectedLightEditorReleasesRender();
    void lightEditorActionsFollowDocument();
    void reopenedLightEditorRoutesOnce();
    void dialogsFollowDocumentWindow();
    void dialogsRejectInvalidOrDuplicateRequests();
    void downloadDialogOutcomes();
    void approvedCloseBlocksDialogs();
    void notificationFollowsOwnerScreen();
    void consoleSubmitsToCurrentDocument();
    void consolePreservesUnavailableInput();
#ifdef Q_OS_LINUX
    void linuxWindowCorners();
    void linuxEditorWindow();
    void linuxOverflowPanelCorners();
#endif
    void tabContextMenuClosesSnapshot_data();
    void tabContextMenuClosesSnapshot();
    void detachWaitsForConfirmation_data();
    void detachWaitsForConfirmation();
    void rejectedDetachPreservesTabOrder();
    void hostCanConfirmDetachImmediately();
};

void MainWindowTests::constructionTreeStartsEmpty() {
    UI::ConstructionTreeModel model;
    QCOMPARE(model.rowCount(), 0);
    QCOMPARE(model.columnCount(), UI::ConstructionTreeModel::ColumnCount);
}

void MainWindowTests::constructionTreeFollowsDocument() {
    UI::UIManager manager;
    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    const UI::DocumentInfo first{TEST_DOCUMENT_ID, {}, QStringLiteral("A")};
    const UI::DocumentInfo second{OTHER_DOCUMENT_ID, {}, QStringLiteral("B")};
    manager.showDocument(first);
    auto *tree = constructionTree();
    QVERIFY(tree);
    QVERIFY(!tree->model());

    UI::ConstructionTreeModel firstModel;
    firstModel.appendRow(new QStandardItem(first.name));
    manager.setConstructionTreeModel(first.id, &firstModel);
    QCOMPARE(tree->model(), &firstModel);
    const auto name = tree->model()->index(0, UI::ConstructionTreeModel::NameColumn);
    const QString edited = QStringLiteral("Edited A");
    QVERIFY(tree->model()->setData(name, edited));

    manager.showDocument(second);
    QVERIFY(!tree->model());
    QStandardItemModel secondModel;
    auto *item = new QStandardItem(second.name);
    item->setEditable(false);
    secondModel.appendRow(item);
    manager.setConstructionTreeModel(second.id, &secondModel);
    QCOMPARE(tree->model(), &secondModel);
    QVERIFY(!tree->model()->flags(item->index()).testFlag(Qt::ItemIsEditable));
    QVERIFY(manager.activateDocumentTab(first.id));
    QCOMPARE(tree->model(), &firstModel);
    QCOMPARE(name.data().toString(), edited);
    manager.closeDocumentTab(first.id);
    QCOMPARE(tree->model(), &secondModel);
    QCOMPARE(item->text(), second.name);
}

void MainWindowTests::constructionTreeReleasesBindings() {
    UI::UIManager manager;
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("A")};
    manager.showDocument(document);
    auto *tree = constructionTree();
    QVERIFY(tree);
    {
        QStandardItemModel temporary;
        manager.setConstructionTreeModel(document.id, &temporary);
        QCOMPARE(tree->model(), &temporary);
    }
    QTRY_VERIFY(!tree->model());
    UI::ConstructionTreeModel model;
    manager.setConstructionTreeModel(document.id, &model);
    manager.setConstructionTreeModel(document.id, nullptr);
    QVERIFY(!tree->model());
    manager.setConstructionTreeModel(document.id, &model);
    manager.closeDocumentTab(document.id);
    QVERIFY(!tree->model());
    manager.showDocument(document);
    QVERIFY(!tree->model());
}

void MainWindowTests::languageRefreshesBindings() {
    auto &translations = UI::TranslationManager::instance();
    QWidget window;
    QLabel label(&window);
    QComboBox combo(&window);
    combo.addItem(QString{});
    QAction action(&window);
    const auto id = UI::TextId::FileSave;
    translations.registerLabel(label, id);
    translations.registerComboBoxItem(combo, 0, id);
    translations.registerToolTip(combo, id);
    translations.registerActionText(action, id);
    window.show();
    for (const auto language : {UI::UiLanguage::English, UI::UiLanguage::Russian, UI::UiLanguage::Belarusian, UI::UiLanguage::English}) {
        QVERIFY(translations.setLanguage(language));
        const auto text = UI::TranslationManager::translatedText(id);
        QVERIFY(!text.isEmpty());
        QCOMPARE(text == QStringLiteral("Save"), language == UI::UiLanguage::English);
        QTRY_COMPARE(label.text(), text);
        QCOMPARE(action.text(), text);
        QCOMPARE(combo.toolTip(), text);
        QCOMPARE(combo.itemText(0), text);
    }
}

void MainWindowTests::resizeKeepsOppositeEdges() {
    const QRect initial(-25, 20, 400, 300);
    const auto resize = [&](Qt::Edges edges, QPoint delta) { return UI::Detail::resizedGeometry(initial, edges, delta, {100, 80}, {500, 380}); };
    QCOMPARE(resize(Qt::LeftEdge | Qt::TopEdge, {800, 600}), QRect(275, 240, 100, 80));
    QCOMPARE(resize(Qt::RightEdge | Qt::BottomEdge, {800, 600}), QRect(-25, 20, 500, 380));
    QCOMPARE(resize(Qt::LeftEdge | Qt::BottomEdge, {-120, -60}), QRect(-125, 20, 500, 240));
    QCOMPARE(resize(Qt::TopEdge | Qt::RightEdge, {-380, -90}), QRect(-25, -60, 100, 380));
    QCOMPARE(resize(Qt::LeftEdge, {20, 20}), QRect(-5, 20, 380, 300));
    QCOMPARE(resize({}, {20, 20}), initial);
}

void MainWindowTests::panelVisibilitySharesPlacement() {
    UI::MainWindow window;
    window.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Panel test")});
    struct Panel {
        UI::EditorPanel panel;
        UI::ActionId action;
        UI::WidgetName widget;
    };
    const Panel panels[]{{UI::EditorPanel::Settings, UI::ActionId::ToggleSettings, UI::WidgetName::SettingsPanel},
                         {UI::EditorPanel::Console, UI::ActionId::ToggleConsole, UI::WidgetName::ConsolePanel},
                         {UI::EditorPanel::ConstructionTree, UI::ActionId::ToggleConstructionTree, UI::WidgetName::ConstructionTreePanel},
                         {UI::EditorPanel::AboutApplication, UI::ActionId::ShowAboutApplication, UI::WidgetName::AboutApplicationPanel}};
    QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
    for (const auto &spec : panels) {
        window.setEditorPanelVisible(spec.panel, true);
        auto *panel = window.findChild<QWidget *>(UI::objectNameFor(spec.widget));
        QVERIFY(panel);
        QTRY_VERIFY(!panel->isHidden());
        const auto position = panel->pos();
        window.dispatchAction({spec.action, {}});
        QVERIFY(panel->isHidden());
        window.dispatchAction({spec.action, {}});
        QVERIFY(!panel->isHidden());
        QCOMPARE(panel->pos(), position);
        window.setEditorPanelVisible(spec.panel, false);
        QVERIFY(panel->isHidden());
    }
    auto *tabs = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::DocumentTabs));
    QVERIFY(tabs);
    window.dispatchAction({UI::ActionId::ToggleDocumentTabs, {}});
    QTRY_VERIFY(tabs->isHidden());
    window.setEditorPanelVisible(UI::EditorPanel::DocumentTabs, true);
    QTRY_VERIFY(!tabs->isHidden());
    QCOMPARE(requests.size(), 0);
}

void MainWindowTests::fileSelectionPreservesSuppliedPath() {
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
    UI::MainWindow window;
    QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
    for (auto id : {UI::ActionId::OpenDocumentFile, UI::ActionId::OpenScriptFile}) {
        const auto path = QStringLiteral("/tmp/Existing file.ourp");
        window.dispatchAction({id, path});
        QCOMPARE(requests.size(), 1);
        const auto result = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(result.id, id);
        QCOMPARE(std::get<QString>(result.payload), path);
        QTimer::singleShot(0, &window, []() {
            if (auto *dialog = qobject_cast<QFileDialog *>(QApplication::activeModalWidget())) {
                dialog->reject();
            }
        });
        window.dispatchAction({id, {}});
        QCOMPARE(requests.size(), 0);
    }
}

void MainWindowTests::historySurvivesEdits() {
    UI::UIManager manager;
    manager.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("A")});
    manager.setEditorPanelVisible(UI::EditorPanel::Console, true);
    auto *input = consoleInput();
    QVERIFY(input);
    QSignalSpy submitted(&manager, &UI::UIManager::consoleCommandRequested);
    QTest::keyClicks(input, "line");
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(submitted.size(), 1);
    const auto history = input->toPlainText();
    QTest::keyClick(input, Qt::Key_Backspace);
    QTest::keySequence(input, QKeySequence::Undo);
    QCOMPARE(input->toPlainText(), history);
    QTest::keyClicks(input, "abc");
    input->selectAll();
    QTest::keySequence(input, QKeySequence::Cut);
    QCOMPARE(input->toPlainText(), history);
    QCOMPARE(QApplication::clipboard()->text(), QStringLiteral("abc"));
    QApplication::clipboard()->setText(QStringLiteral("one\ntwo"));
    QTest::keySequence(input, QKeySequence::Paste);
    QCOMPARE(input->toPlainText(), history + QStringLiteral("one two"));
    input->selectAll();
    QTest::keyClick(input, Qt::Key_Delete);
    QCOMPARE(input->toPlainText(), history);
    QInputMethodEvent ime;
    ime.setCommitString(QStringLiteral("Ж"), -2, 2);
    QApplication::sendEvent(input, &ime);
    QCOMPARE(input->toPlainText(), history + QStringLiteral("Ж"));
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(submitted.size(), 2);
    QCOMPARE(submitted.last().last().toString(), QStringLiteral("Ж"));
}

void MainWindowTests::tooltipPlaybackFollowsVisibility() {
    QWidget anchor;
    anchor.show();
    UI::ConstraintToolTipPanel tip;
    tip.showFor(UI::ConstraintType::Distance, &anchor);
    QPointer<QMovie> first = tip.findChild<QMovie *>();
    QVERIFY(first);
    QCOMPARE(first->state(), QMovie::Running);
    tip.hide();
    QCOMPARE(first->state(), QMovie::NotRunning);
    QEvent language(QEvent::LanguageChange);
    QApplication::sendEvent(&tip, &language);
    QVERIFY(first);
    QCOMPARE(first->state(), QMovie::NotRunning);
    tip.showFor(UI::ConstraintType::Distance, &anchor);
    QCOMPARE(tip.findChild<QMovie *>(), first.data());
    QCOMPARE(first->state(), QMovie::Running);
    tip.showFor(UI::SnapTool::Midpoint, &anchor);
    QVERIFY(!first);
    QCOMPARE(tip.findChildren<QMovie *>().size(), 1);
    tip.hide();
    QCOMPARE(tip.findChild<QMovie *>()->state(), QMovie::NotRunning);
}

void MainWindowTests::saveAsUsesActiveTab() {
    UI::UIManager manager;
    manager.showEditorPage();
    auto *window = topLevelWindow<UI::MainWindow>();
    QVERIFY(window);
    auto *action = window->findChild<QAction *>(UI::actionObjectName(UI::ActionId::SaveDocumentAs));
    QVERIFY(action);
    QVERIFY(!action->isEnabled());
    QVERIFY(action->shortcut().isEmpty());
    QSignalSpy paths(&manager, &UI::UIManager::savePathSelected);
    QSignalSpy choices(&manager, &UI::UIManager::unsavedChangesChoice);
    QSignalSpy actions(&manager, &UI::UIManager::actionRequested);
    const auto existing = QDir::home().filePath(QStringLiteral("Existing.ourp"));
    manager.showDocument({1, existing, QStringLiteral("Existing")});
    manager.showDocument({2, {}, QStringLiteral("Drawing.OURP.ourp")});
    QVERIFY(action->isEnabled());
    action->trigger();
    QTRY_VERIFY(QApplication::activeModalWidget());
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(!dialog->findChild<QPushButton *>(QStringLiteral("ui.dialog.discardChanges")));
    auto *input = dialog->findChild<QLineEdit *>();
    QVERIFY(input);
    QCOMPARE(input->text(), QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)).filePath(QStringLiteral("Drawing.ourp")));
    clickModalButton(QStringLiteral("ui.dialog.cancel"));
    QCOMPARE(paths.size(), 0);
    QCOMPARE(choices.size(), 0);
    QVERIFY(window->activeDocument().path.isEmpty());
    QVERIFY(manager.activateDocumentTab(1));
    action->trigger();
    QTRY_VERIFY(QApplication::activeModalWidget());
    input = QApplication::activeModalWidget()->findChild<QLineEdit *>();
    QVERIFY(input);
    QCOMPARE(input->text(), existing);
    const auto updated = QDir::home().filePath(QStringLiteral("Copy.ourp"));
    input->setText(updated);
    clickModalButton(QStringLiteral("ui.dialog.accept"));
    QCOMPARE(paths.size(), 1);
    QCOMPARE(paths.first().first().toULongLong(), 1ULL);
    QCOMPARE(paths.first().last().toString(), updated);
    QCOMPARE(window->activeDocument().path, existing);
    QCOMPARE(choices.size(), 0);
    actions.clear();
    for (auto id : {UI::ActionId::SaveDocument, UI::ActionId::SaveAllDocuments}) {
        auto *ordinary = window->findChild<QAction *>(UI::actionObjectName(id));
        QVERIFY(ordinary);
        ordinary->trigger();
        QCOMPARE(actions.size(), 1);
        QCOMPARE(actions.takeFirst().first().value<UI::ActionRequest>().id, id);
    }
}

void MainWindowTests::escapeRestoresDragSource() {
    UI::TabPanelWidget tabs;
    auto *first = tabs.addDocumentTab({1, {}, QStringLiteral("First")});
    auto *second = tabs.addDocumentTab({2, {}, QStringLiteral("Second")});
    tabs.show();
    QTRY_VERIFY(first->x() < second->x());
    QSignalSpy detach(&tabs, &UI::TabPanelWidget::documentDetachRequested);
    const auto outside = tabs.mapToGlobal(QPoint(tabs.width(), tabs.height() + 100));
    const auto left = tabs.mapToGlobal(QPoint(0, tabs.rect().center().y()));
    second->dragMoved(second, outside, true);
    second->dragMoved(second, left, true);
    QTest::keyClick(&tabs, Qt::Key_Escape);
    second->dragFinished(second, outside, true);
    QCOMPARE(detach.size(), 0);
    QCOMPARE(tabs.activeTab(), second);
    QVERIFY(!tabs.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::FloatingDocumentTabPreview)));
    QTRY_VERIFY(first->isVisible() && second->isVisible() && first->x() < second->x());
}

void MainWindowTests::projectRowsAreVirtualized() {
    UI::DocumentLoaderWidget loader;
    loader.resize(360, 680);
    loader.show();
    auto *view = loader.findChild<QListView *>();
    auto *search = loader.findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::ProjectSearchInput));
    QVERIFY(view && search);
    QVector<UI::DocumentFileInfo> entries;
    for (int i = 0; i < 10000; ++i) {
        entries.append(UI::DocumentFileInfo{QStringLiteral("Drawing %1").arg(i), QStringLiteral("/docs/%1.ourp").arg(i)});
    }
    entries.append(entries.first());
    entries.append(UI::DocumentFileInfo{});
    loader.setDocuments(entries);
    QTRY_COMPARE(view->model()->rowCount(), 10000);
    QVERIFY(loader.findChildren<QWidget *>().size() < 100);
    QVERIFY(!view->findChild<QLineEdit *>());
    const auto item = view->model()->index(78, 0);
    view->setCurrentIndex(item);
    const auto selected = item.data().toString();
    const auto position = view->verticalScrollBar()->value();
    loader.setDocuments(entries);
    QCOMPARE(view->verticalScrollBar()->value(), position);
    QCOMPARE(view->currentIndex().data().toString(), selected);
    search->setText(QStringLiteral("  /DOCS/78.ourp "));
    QCOMPARE(view->model()->rowCount(), 1);
    QCOMPARE(view->currentIndex().data().toString(), selected);
    const auto file = entries.at(78);
    loader.setDocuments({entries.at(11), file});
    QCOMPARE(view->currentIndex().data().toString(), selected);
    QSignalSpy opened(&loader, &UI::DocumentLoaderWidget::documentOpenRequested);
    QTest::keyClick(view, Qt::Key_Return);
    QCOMPARE(opened.size(), 1);
    QCOMPARE(opened.first().first().toString(), file.path);
    QSignalSpy renamed(&loader, &UI::DocumentLoaderWidget::documentRenameRequested);
    QTest::keyClick(view, Qt::Key_F2);
    auto *edit = view->findChild<QLineEdit *>();
    QVERIFY(edit);
    edit->setText(QStringLiteral("Updated"));
    QTest::keyClick(edit, Qt::Key_Return);
    QTRY_COMPARE(renamed.size(), 1);
    QCOMPARE(renamed.first().first().toString(), file.path);
    QCOMPARE(renamed.first().last().toString(), QStringLiteral("Updated"));
    loader.renameDocument(file.path, QStringLiteral("Updated"));
    QCOMPARE(view->currentIndex().data().toString(), QStringLiteral("Updated"));
    QSignalSpy deleted(&loader, &UI::DocumentLoaderWidget::documentDeleteRequested);
    QTest::keyClick(view, Qt::Key_Delete);
    clickModalButton(QStringLiteral("ui.dialog.accept"));
    QCOMPARE(deleted.size(), 1);
    QCOMPARE(deleted.first().first().toString(), file.path);
    loader.setDocuments({entries.at(11)});
    QCOMPARE(view->model()->rowCount(), 0);
    QVERIFY(!view->currentIndex().isValid());
    QVERIFY(loader.findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::NoMatchingProjects))->isVisible());
    loader.setDocuments({});
    QVERIFY(loader.findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::EmptyDocumentList))->isVisible());
}

void MainWindowTests::pendingViewShowsStatus() {
    UI::MainWindow window;
    window.show();
    auto *render = new PendingRenderWindow;
    window.setMainEditorWindowRender(render);
    window.showDocument({1, {}, QStringLiteral("Main")});
    auto *start = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::StartPage));
    auto *status = window.findChild<QLabel *>(QStringLiteral("ui.status.waitForFrame"));
    QVERIFY(start && start->isHidden());
    QVERIFY(status && !status->isHidden());
    QVERIFY(!window.findChild<QObject *>(QStringLiteral("ui.window.pageOpacity")));
    render->frameSwapped();
    QTRY_VERIFY(status->isHidden());
    UI::LightEditorWindow light({2, {}, QStringLiteral("Light")});
    auto *other = new PendingRenderWindow;
    light.setQWindowRender(other);
    light.present(false);
    auto *pending = light.findChild<QLabel *>(QStringLiteral("ui.status.waitForFrame"));
    QVERIFY(pending && !pending->isHidden());
    other->frameSwapped();
    QTRY_VERIFY(pending->isHidden());
}

void MainWindowTests::compiledButtonStyles() {
    UI::ToolButton button(UI::ButtonName::OpenDirectory);
    for (const auto variant : {UI::ButtonVariant::Path, UI::ButtonVariant::SettingsPath}) {
        button.setButtonStyle(variant);
        const auto *style = button.buttonStyle();
        QVERIFY(style);
        QCOMPARE(button.size(), QSize(34, 34));
        QCOMPARE(button.iconSize(), QSize(20, 20));
        for (const auto theme : {UI::ThemeVariant::Main, UI::ThemeVariant::Dark, UI::ThemeVariant::Light}) {
            UI::AppTheme::applyTo(*qApp, theme);
            const auto &palette = UI::AppTheme::currentPalette();
            QCOMPARE(palette.*(style->foreground), palette.primaryText);
            QCOMPARE(palette.*(style->hover), palette.surfaceHover);
            for (const qreal dpr : {1.0, 1.25, 1.5, 2.0}) {
                QImage image(button.size() * dpr, QImage::Format_ARGB32_Premultiplied);
                image.setDevicePixelRatio(dpr);
                for (bool enabled : {false, true}) {
                    button.setEnabled(enabled);
                    image.fill(Qt::transparent);
                    button.render(&image);
                    QCOMPARE(button.size(), QSize(style->size, style->size));
                    QVERIFY(!image.isNull());
                }
            }
        }
    }
    UI::AppTheme::applyTo(*qApp);
}

void MainWindowTests::callbacksAndDocumentText() {
    QPointer<UI::MainWindow> window = new UI::MainWindow;
    window->present(false, [&window] { delete window.data(); });
    QVERIFY(window.isNull());
    QCoreApplication::processEvents();

    const QString name = QStringLiteral("<b>abc & def</b>");
    UI::DocumentTabWidget tab({1, {}, name});
    auto *button = tab.findChild<QPushButton *>(UI::objectNameFor(UI::WidgetName::DocumentTabNameButton));
    QVERIFY(button);
    QCOMPARE(button->toolTip(), Qt::convertFromPlainText(name));
    const QString path = QStringLiteral("/home/a&b.ourp");
    tab.setDocumentInfo({1, path, name});
    QCOMPARE(button->toolTip(), path);
}

void MainWindowTests::uiUpdateInvalidation() {
    QWidget root;
    UI::ActionSystem actions(&root);
    UI::FileMenu menu(actions, &root);
    const auto font = menu.font();
    const auto initial = menu.itemContentWidth(font);
    auto *extra = menu.addAction(QString(120, QLatin1Char('X')));
    QVERIFY(menu.itemContentWidth(font) > initial);
    extra->setText(QStringLiteral("X"));
    QCOMPARE(menu.itemContentWidth(font), initial);
    extra->setText(QStringLiteral("Y\t") + QString(120, QLatin1Char('M')));
    QVERIFY(menu.itemContentWidth(font) > initial);
    menu.removeAction(extra);
    QCOMPARE(menu.itemContentWidth(font), initial);
    auto large = font;
    large.setPixelSize(60);
    QVERIFY(menu.itemContentWidth(large) > initial);
    QCOMPARE(menu.itemContentWidth(font), initial);

    const QString path = QStringLiteral("/docs/data.ourp");
    UI::RecentFilesMenu recent(actions, &root);
    recent.setRecentFiles({path, path, {}});
    QCOMPARE(recent.actions().size(), 1);
    QPointer<QAction> original = recent.actions().first();
    recent.setRecentFiles({path});
    QCOMPARE(recent.actions().first(), original.data());
    const int normal = recent.itemContentWidth(font);
    const auto label = original->text();
    QCOMPARE(normal, QFontMetrics(font, &recent).horizontalAdvance(label) + UI::Metrics::Menus::MENU_EXPORT_TEXT_WIDTH_EXTRA);
    original->setText(QString(120, QLatin1Char('X')));
    QVERIFY(recent.itemContentWidth(font) > normal);
    original->setText(label);
    QCOMPARE(recent.itemContentWidth(font), normal);
    QVERIFY(recent.itemContentWidth(large) > normal);
    QCOMPARE(recent.itemContentWidth(font), normal);
    auto *longName = recent.addAction(QString(120, QLatin1Char('Y')));
    QVERIFY(recent.itemContentWidth(font) > normal);
    recent.removeAction(longName);
    QCOMPARE(recent.itemContentWidth(font), normal);
    UI::Detail::ProjectListModel projects;
    const QVector<UI::DocumentFileInfo> entries{{QStringLiteral("Alpha"), path}};
    projects.replace(entries);
    QSignalSpy resets(&projects, &QAbstractItemModel::modelReset);
    QSignalSpy updates(&projects, &QAbstractItemModel::dataChanged);
    QPersistentModelIndex persistent(projects.index(0, 0));
    projects.replace(entries);
    projects.rename(path, QStringLiteral("Beta"));
    QCOMPARE(resets.size(), 0);
    QCOMPARE(updates.size(), 1);
    QCOMPARE(persistent.data().toString(), QStringLiteral("Beta"));
    projects.filter(QStringLiteral("beta"));
    projects.rename(path, QStringLiteral("Other"));
    QCOMPARE(projects.rowCount(), 0);
    projects.rename(path, QStringLiteral("Beta"));
    QCOMPARE(projects.rowCount(), 1);
}

void MainWindowTests::tabInPlaceReorder() {
    UI::TabPanelWidget panel;
    panel.resize(900, 40);
    auto *left = panel.addDocumentTab({1, {}, QStringLiteral("First")});
    auto *middle = panel.addDocumentTab({2, {}, QStringLiteral("Second")});
    auto *right = panel.addDocumentTab({3, {}, QStringLiteral("Third")});
    panel.show();
    QTRY_VERIFY(left->x() < middle->x() && middle->x() < right->x());
    auto *layout = left->parentWidget()->layout();
    auto *untouched = layout->itemAt(0);
    auto *moved = layout->itemAt(2);
    auto toMiddle = middle->mapToGlobal(QPoint(1, 1));
    right->dragMoved(right, toMiddle, false);
    QCOMPARE(layout->itemAt(0), untouched);
    QCOMPARE(layout->itemAt(1), moved);
    QTest::keyClick(&panel, Qt::Key_Escape);
    QTRY_VERIFY(left->x() < middle->x() && middle->x() < right->x());
    auto toLeft = left->mapToGlobal(QPoint(1, 1));
    right->dragMoved(right, toLeft, false);
    right->dragFinished(right, toLeft, false);
    QTRY_VERIFY(right->x() < left->x() && left->x() < middle->x());
    QCOMPARE(panel.activeTab(), right);
    right->nameButton()->setFocus(Qt::TabFocusReason);
    QTest::keyClick(right->nameButton(), Qt::Key_Right);
    QTRY_VERIFY(left->nameButton()->hasFocus());
}

void MainWindowTests::commandsFollowDocument() {
    UI::UIManager manager;
    const UI::DocumentInfo first{1, {}, QStringLiteral("First")};
    const UI::DocumentInfo second{2, {}, QStringLiteral("Second")};
    manager.showDocument(first);
    auto *main = topLevelWindow<UI::MainWindow>();
    QVERIFY(main);
    auto *actions = main->findChild<UI::ActionSystem *>();
    QVERIFY(actions);
    auto *undo = actions->action(UI::ActionId::Undo);
    auto *redo = actions->action(UI::ActionId::Redo);
    QVERIFY(undo && redo);
    manager.setUndoRedoEnabled(first.id, false, true);
    manager.showDocument(second);
    manager.setUndoRedoEnabled(second.id, true, false);
    manager.setUndoRedoEnabled(first.id, false, false);
    QVERIFY(undo->isEnabled() && !redo->isEnabled());
    QVERIFY(manager.activateDocumentTab(first.id));
    QVERIFY(!undo->isEnabled() && !redo->isEnabled());
    QSignalSpy sent(&manager, &UI::UIManager::actionRequested);
    actions->dispatch({UI::ActionId::Undo, {}});
    QCOMPARE(sent.size(), 0);
    manager.setActionEnabled(UI::ActionId::Undo, true);
    QVERIFY(undo->isEnabled());
    actions->dispatch({UI::ActionId::Undo, {}});
    QCOMPARE(sent.size(), 1);
    manager.setActionEnabled(UI::ActionId::OpenDocumentFile, false);
    actions->dispatch({UI::ActionId::OpenDocumentFile, QStringLiteral("/ignored.ourp")});
    QCOMPARE(sent.size(), 1);
    const UI::SketchAction diameter{UI::ConstraintType::Diameter};
    manager.setSketchActionsEnabled({diameter}, false);
    actions->dispatch({UI::ActionId::ActivateSketchAction, diameter});
    QCOMPARE(sent.size(), 1);
    manager.closeDocumentTab(first.id);
    manager.setUndoRedoEnabled(first.id, false, false);
    manager.showDocument(first);
    QVERIFY(undo->isEnabled() && redo->isEnabled());
    const auto snap = UI::ActionId::ToggleMidpointSnapTool;
    manager.setActionEnabled(snap, false);
    actions->setSnapShortcutsEnabled(false);
    actions->setSnapShortcutsEnabled(true);
    QVERIFY(!actions->action(snap)->isEnabled());
}

void MainWindowTests::tabSnapshotLifetime() {
    using UI::TabStripSlide;
    QCOMPARE(TabStripSlide::frameSizeFor(QSize(101, 31), 1.25), QSize(127, 39));
    QCOMPARE(TabStripSlide::frameSizeFor(QSize(101, 31), 1.5), QSize(152, 47));
    QCOMPARE(TabStripSlide::frameSizeFor(QSize(400, 64), 2.0), QSize(800, 128));
    QVERIFY(TabStripSlide::frameSizeFor(QSize(1920, 1080), 2.0).isEmpty());
    QVERIFY(TabStripSlide::frameSizeFor(QSize(10, 10), 0.0).isEmpty());
    QVERIFY(TabStripSlide::frameSizeFor(QSize(), 1).isEmpty());

    class Counter final : public QObject {
    public:
        int paints{};
        int resizes{};
        bool eventFilter(QObject *, QEvent *event) override {
            paints += event->type() == QEvent::Paint;
            resizes += event->type() == QEvent::Resize;
            return false;
        }
    } stripEvents, documentEvents;
    class Style final : public QCommonStyle {
    public:
        bool animations{true};
        int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *result) const override {
            if (hint == SH_Widget_Animation_Duration) {
                return animations ? 200 : 0;
            }
            return QCommonStyle::styleHint(hint, option, widget, result);
        }
    } style;
    QWidget root;
    root.setFocusPolicy(Qt::StrongFocus);
    auto *layout = new QVBoxLayout(&root);
    auto *tabs = new UI::TabPanelWidget(&root);
    auto *strip = new TabStripSlide(tabs, &root);
    strip->setStyle(&style);
    layout->addWidget(strip);
    auto *document = new QWidget(&root);
    layout->addWidget(document, 1);
    auto *tab = tabs->addDocumentTab({1, {}, QStringLiteral("First")});
    root.resize(720, 440);
    root.show();
    root.setFocus();
    QCoreApplication::processEvents();
    QVERIFY(tabs->canSnapshot());
    auto *slide = strip->findChild<QVariantAnimation *>(QString(), Qt::FindDirectChildrenOnly);
    QVERIFY(slide);
    tabs->installEventFilter(&stripEvents);
    document->installEventFilter(&documentEvents);
    const auto normal = document->geometry();
    strip->setExpanded(false);
    QVERIFY(strip->hasSnapshot());
    slide->pause();
    QCOMPARE(stripEvents.paints, 1);
    const int count = stripEvents.paints;
    for (int step = 1; step < 8; ++step) {
        slide->setCurrentTime(slide->duration() * step / 8);
        const auto frame = strip->grab();
        QVERIFY(!frame.isNull());
        QCOMPARE(stripEvents.paints, count);
        QCOMPARE(document->geometry(), normal);
    }
    QCOMPARE(documentEvents.resizes, 0);
    strip->setExpanded(true);
    QVERIFY(strip->hasSnapshot());
    QCOMPARE(stripEvents.paints, count);
    slide->setCurrentTime(slide->duration());
    QVERIFY(!strip->hasSnapshot());
    QVERIFY(tabs->isVisible());
    QCOMPARE(documentEvents.resizes, 0);

    strip->setExpanded(false);
    QVERIFY(strip->hasSnapshot());
    slide->setCurrentTime(slide->duration());
    layout->activate();
    QVERIFY(!strip->hasSnapshot());
    QVERIFY(strip->isHidden());
    QCOMPARE(documentEvents.resizes, 1);
    strip->setExpanded(true);
    QVERIFY(strip->hasSnapshot());
    QCOMPARE(documentEvents.resizes, 2);
    tab->setDocumentName(QStringLiteral("Updated"));
    QVERIFY(!strip->hasSnapshot());
    QVERIFY(tabs->isVisible());
    QCOMPARE(document->geometry(), normal);

    strip->setExpanded(false);
    QVERIFY(strip->hasSnapshot());
    QEvent theme(QEvent::PaletteChange);
    QCoreApplication::sendEvent(tabs, &theme);
    QVERIFY(!strip->hasSnapshot());
    strip->setExpanded(true);
    QVERIFY(strip->hasSnapshot());
    root.resize(root.width() + 20, root.height());
    layout->activate();
    QVERIFY(!strip->hasSnapshot());
    style.animations = false;
    strip->setExpanded(false);
    QVERIFY(!strip->hasSnapshot());
    QVERIFY(strip->isHidden());
    strip->setExpanded(true);
    QVERIFY(!strip->hasSnapshot());
    QVERIFY(tabs->isVisible());
}

void MainWindowTests::iconPixmapsAreBounded() {
    const QSize size(16, 16);
    const int limit = 16 * 16 * 4 * 2;
    UI::Detail::IconPixmapCache cache(limit);
    QPixmap plain(size);
    plain.fill(Qt::white);
    QPixmap checked(size);
    checked.fill(Qt::red);
    QIcon icon;
    icon.addPixmap(plain, QIcon::Normal, QIcon::Off);
    icon.addPixmap(plain, QIcon::Disabled, QIcon::Off);
    icon.addPixmap(checked, QIcon::Normal, QIcon::On);
    const auto load = [&](QIcon::Mode mode, QIcon::State state, QColor color) { return cache.get(icon, size, 1.0, mode, state, color); };
    const auto blue = load(QIcon::Normal, QIcon::Off, Qt::blue);
    QCOMPARE(blue.toImage().pixelColor(8, 8), QColor(Qt::blue));
    QCOMPARE(load(QIcon::Normal, QIcon::Off, Qt::blue).cacheKey(), blue.cacheKey());
    const auto green = load(QIcon::Disabled, QIcon::Off, Qt::green);
    QCOMPARE(green.toImage().pixelColor(8, 8), QColor(Qt::green));
    QCOMPARE(load(QIcon::Normal, QIcon::On, Qt::blue).toImage().pixelColor(8, 8), QColor(Qt::red));
    QVERIFY(cache.pixelBytes() > 0 && cache.pixelBytes() <= limit);
    QVERIFY(load(QIcon::Normal, QIcon::Off, Qt::blue).cacheKey() != blue.cacheKey());

    QPainter painter(&plain);
    painter.fillRect(0, 0, 8, 16, Qt::red);
    painter.end();
    const auto artwork = cache.get(QIcon(plain), size, 1.0, QIcon::Normal, QIcon::Off, Qt::blue).toImage();
    QCOMPARE(artwork.pixelColor(0, 0), QColor(Qt::red));
    QCOMPARE(artwork.pixelColor(15, 15), QColor(Qt::white));
    cache.clear();
    QCOMPARE(cache.pixelBytes(), 0);
    UI::Detail::IconPixmapCache tiny(1);
    QVERIFY(!tiny.get(icon, size, 1.0, QIcon::Normal, QIcon::Off, Qt::blue).isNull());
    QCOMPARE(tiny.pixelBytes(), 0);
}

void MainWindowTests::lightActionsStartWithHostState() {
    using UI::ActionId;
    UI::UIManager manager;
    const UI::DocumentInfo drawing{TEST_DOCUMENT_ID, {}, QStringLiteral("Model")};
    manager.showDocument(drawing);
    manager.setActionEnabled(ActionId::SaveDocument, false);
    manager.setActionVisible(ActionId::ReturnDocumentToMain, false);
    manager.setActionActive(ActionId::Undo, true);
    manager.setUndoRedoEnabled(drawing.id, false, true);
    QSignalSpy sent(&manager, &UI::UIManager::actionRequested);
    const auto checkWindow = [&](UI::LightEditorWindow *light) {
        QVERIFY(light);
        auto *actions = light->findChild<UI::ActionSystem *>();
        QVERIFY(actions);
        QVERIFY(!actions->action(ActionId::SaveDocument)->isEnabled());
        QVERIFY(!actions->action(ActionId::Undo)->isEnabled());
        QVERIFY(actions->action(ActionId::Undo)->isChecked());
        QVERIFY(actions->action(ActionId::Redo)->isEnabled());
        QVERIFY(!actions->action(ActionId::ReturnDocumentToMain)->isVisible());
        actions->dispatch({ActionId::Undo, {}});
        actions->dispatch({ActionId::SaveDocument, drawing.id});
        QVERIFY(sent.isEmpty());
    };
    checkWindow(openNewLightEditor(manager, drawing));
    manager.closeLightEditorWindow(drawing.id);
    auto *current = openNewLightEditor(manager, drawing);
    checkWindow(current);
    manager.setActionEnabled(ActionId::Undo, true);
    auto *actions = current->findChild<UI::ActionSystem *>();
    actions->dispatch({ActionId::Undo, {}});
    verifyDocumentAction(sent, ActionId::Undo, drawing.id);
    manager.closeDocumentTab(drawing.id);
    manager.setUndoRedoEnabled(drawing.id, true, false);
    manager.closeLightEditorWindow(drawing.id);
    auto *detached = openNewLightEditor(manager, drawing);
    QVERIFY(detached);
    QVERIFY(!detached->findChild<UI::ActionSystem *>()->action(ActionId::Redo)->isEnabled());
}

void MainWindowTests::menuIndicatorsReflectState() {
    UI::AppTheme::applyTo(*qApp);
    QMenu plain;
    UI::ActionSystem actions(&plain);
    UI::FileMenu library(actions, &plain);
    for (QMenu *menu : {&plain, static_cast<QMenu *>(&library)}) {
        const auto indicator = [menu](QStyleOptionMenuItem::CheckType kind, bool checked, bool enabled) {
            QImage image(180, 34, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
            QPainter painter(&image);
            QStyleOptionMenuItem item;
            item.initFrom(menu);
            item.rect = image.rect();
            item.state.setFlag(QStyle::State_Enabled, enabled);
            item.checkType = kind;
            item.checked = checked;
            item.text = QStringLiteral("Menu item");
            menu->style()->drawControl(QStyle::CE_MenuItem, &item, &painter, menu);
            painter.end();
            return image.copy(0, 0, 26, image.height());
        };
        for (bool enabled : {true, false}) {
            const auto tick = indicator(QStyleOptionMenuItem::NonExclusive, true, enabled);
            const auto dot = indicator(QStyleOptionMenuItem::Exclusive, true, enabled);
            QVERIFY(tick != dot);
            QVERIFY(tick != indicator(QStyleOptionMenuItem::NonExclusive, false, enabled));
            QVERIFY(dot != indicator(QStyleOptionMenuItem::Exclusive, false, enabled));
        }
    }
}

void MainWindowTests::recentPopupFitsScreen() {
    for (const QRect available : {QRect(0, 0, 800, 540), QRect(-1536, -120, 1536, 822), QRect(1920, 80, 1280, 680)}) {
        for (const QPoint corner : {available.topLeft(), available.topRight(), available.bottomLeft(), available.bottomRight()}) {
            QRect anchor(corner, QSize(100, 50));
            if (corner.x() == available.right()) {
                anchor.moveRight(corner.x());
            }
            if (corner.y() == available.bottom()) {
                anchor.moveBottom(corner.y());
            }
            const auto one = UI::RecentFilesMenu::popupGeometry(available, anchor, QRect(corner - QPoint(2, 2), QSize(250, 220)));
            QVERIFY(available.contains(one));
            QVERIFY(!one.intersects(anchor));
            const auto huge = UI::RecentFilesMenu::popupGeometry(available, anchor, QRect(corner, QSize(6000, 4000)));
            QCOMPARE(huge, available);
        }
    }
    QMenu parent;
    UI::ActionSystem actions(&parent);
    UI::RecentFilesMenu popup(actions, &parent);
    popup.setRecentFiles({QString(2000, QChar('X')) + QStringLiteral(".ourp")});
    parent.addMenu(&popup);
    parent.popup(QGuiApplication::primaryScreen()->availableGeometry().bottomRight());
    popup.popup(parent.frameGeometry().bottomRight());
    QTRY_VERIFY(popup.isVisible());
    QTRY_VERIFY(parent.screen()->availableGeometry().contains(popup.frameGeometry()));
}

void MainWindowTests::projectRowActions() {
    using namespace UI::Metrics::StartPage;
    UI::DocumentLoaderWidget loader;
    loader.resize(480, 600);
    loader.show();
    const UI::DocumentFileInfo file{QStringLiteral("Draft"), QStringLiteral("/docs/example.ourp")};
    const UI::DocumentFileInfo duplicate{QStringLiteral("Ignored"), file.path};
    const QVector<UI::DocumentFileInfo> repeated{{}, file, duplicate, {}};
    loader.setDocuments(repeated);
    auto *view = loader.findChild<QListView *>();
    QVERIFY(view);
    QTRY_VERIFY(view->isVisible());
    const auto index = view->model()->index(0, 0);
    view->setCurrentIndex(index);
    QSignalSpy resets(view->model(), &QAbstractItemModel::modelReset);
    loader.setDocuments(repeated);
    QCOMPARE(resets.size(), 0);
    const auto rect = view->visualRect(index);
    const int side = DOCUMENT_FILE_ACTION_BUTTON_SIZE;
    const int advance = side + UI::Metrics::Tools::TOOLBAR_BUTTON_GAP;
    QPoint remove(rect.right() + 1 - DOCUMENT_FILE_INSET_RIGHT - side / 2, rect.top() + DOCUMENT_FILE_INSET_TOP + side / 2);
#ifdef OURPAINT_WASM
    remove.rx() -= advance;
#endif
    const auto rename = remove - QPoint(advance, 0);
    auto *viewport = view->viewport();
    const auto hint = [viewport](const QPoint &point) {
        QHelpEvent help(QEvent::ToolTip, point, viewport->mapToGlobal(point));
        QApplication::sendEvent(viewport, &help);
        const auto text = QToolTip::text();
        QToolTip::hideText();
        return text;
    };
    QCOMPARE(hint(rename), UI::TranslationManager::translatedText(UI::TextId::EditDocumentTooltip));
    QCOMPARE(hint(remove), UI::TranslationManager::translatedText(UI::TextId::DeleteDocumentTooltip));
    QSignalSpy deleted(&loader, &UI::DocumentLoaderWidget::documentDeleteRequested);
    QSignalSpy opened(&loader, &UI::DocumentLoaderWidget::documentOpenRequested);
    QTest::mouseClick(viewport, Qt::LeftButton, Qt::NoModifier, rename);
    QPointer<QLineEdit> input = view->findChild<QLineEdit *>();
    QVERIFY(input);
    input->setText(QStringLiteral("Pending"));
    loader.setDocuments({file, duplicate});
    QCOMPARE(resets.size(), 0);
    QVERIFY(input && input->isVisible());
    QCOMPARE(input->text(), QStringLiteral("Pending"));
    QTest::keyClick(input, Qt::Key_Escape);
    QTRY_VERIFY(!input || !input->isVisible());
    QTest::mouseClick(viewport, Qt::LeftButton, Qt::NoModifier, remove);
    QTRY_VERIFY(QApplication::activeModalWidget());
    auto *panel = QApplication::activeModalWidget();
    loader.setDocuments(repeated);
    QCOMPARE(resets.size(), 0);
    QCOMPARE(QApplication::activeModalWidget(), panel);
    clickModalButton(QStringLiteral("ui.dialog.accept"));
    QCOMPARE(deleted.size(), 1);
    QCOMPARE(deleted.first().first().toString(), file.path);
    QCOMPARE(opened.size(), 0);
    QTest::keyClick(view, Qt::Key_F10, Qt::ShiftModifier);
    QTRY_VERIFY(QApplication::activePopupWidget());
    auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    QVERIFY(menu);
    const auto actions = menu->actions();
    QVERIFY(actions.size() >= 2);
    QCOMPARE(actions.at(0)->text(), UI::TranslationManager::translatedText(UI::TextId::EditDocumentTooltip));
    QCOMPARE(actions.at(1)->text(), UI::TranslationManager::translatedText(UI::TextId::DeleteDocumentTooltip));
#ifdef OURPAINT_WASM
    QCOMPARE(actions.at(2)->text(), UI::TranslationManager::translatedText(UI::TextId::FileDownload));
#endif
    menu->setActiveAction(actions.at(1));
    QTest::keyClick(menu, Qt::Key_Return);
    QTRY_VERIFY(QApplication::activeModalWidget());
    loader.setDocuments({});
    QCOMPARE(resets.size(), 1);
    QTRY_VERIFY(!QApplication::activeModalWidget());
    QCOMPARE(deleted.size(), 1);
}

void MainWindowTests::tabKeyboard() {
    UI::AppTheme::applyTo(*qApp);
    QWidget root;
    auto *layout = new QVBoxLayout(&root);
    auto *host = new QLineEdit(&root);
    layout->addWidget(host);
    auto *tabs = new UI::TabPanelWidget(&root);
    layout->addWidget(tabs);
    auto *first = tabs->addDocumentTab({1, {}, QStringLiteral("Drawing")});
    auto *second = tabs->addDocumentTab({2, {}, QStringLiteral("Plan")});
    auto *name = first->nameButton();
    auto *close = first->findChild<QToolButton *>(UI::objectNameFor(UI::WidgetName::DocumentTabCloseButton));
    auto *add = tabs->findChild<QToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
    QVERIFY(close && add);
    root.resize(720, 140);
    root.show();
    host->setFocus();
    QTRY_VERIFY(host->hasFocus());
    QSignalSpy creates(tabs, &UI::TabPanelWidget::documentCreationRequested);
    QSignalSpy closes(tabs, &UI::TabPanelWidget::documentCloseRequested);
    QTest::keyClick(host, Qt::Key_Space);
    QTest::keyClick(host, Qt::Key_Left);
    QCOMPARE(host->text(), QStringLiteral(" "));
    QCOMPARE(host->cursorPosition(), 0);
    QCOMPARE(tabs->activeTab(), second);
    QCOMPARE(creates.size(), 0);
    QCOMPARE(closes.size(), 0);
    QVERIFY(name->focusPolicy() & Qt::TabFocus);
    QVERIFY(close->focusPolicy() & Qt::TabFocus);
    QVERIFY(add->focusPolicy() & Qt::TabFocus);
    QVERIFY(!add->accessibleName().isEmpty());
    QVERIFY(close->accessibleName().contains(first->title()));
    const auto unfocused = name->grab().toImage();
    QTest::keyClick(host, Qt::Key_Tab);
    QTRY_VERIFY(name->hasFocus());
    QVERIFY(!tabs->canSnapshot());
    QVERIFY(unfocused != name->grab().toImage());
    QTest::keyClick(name, Qt::Key_Right);
    QCOMPARE(QApplication::focusWidget(), second->nameButton());
    QTest::keyClick(second->nameButton(), Qt::Key_Left);
    QCOMPARE(QApplication::focusWidget(), name);
    QTest::keyClick(name, Qt::Key_Space);
    QCOMPARE(tabs->activeTab(), first);
    QTest::keyClick(name, Qt::Key_Tab);
    QTRY_VERIFY(close->hasFocus());
    QTest::keyClick(close, Qt::Key_Space);
    QCOMPARE(closes.size(), 1);
    QCOMPARE(closes.first().first().toULongLong(), 1ULL);
    for (int step = 0; step < 4 && !add->hasFocus(); ++step) {
        QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
    }
    QVERIFY(add->hasFocus());
    QTest::keyClick(add, Qt::Key_Space);
    auto *input = qobject_cast<QLineEdit *>(QApplication::focusWidget());
    QVERIFY(input && input != host);
    input->setText(QStringLiteral("Third"));
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(creates.size(), 1);
    QCOMPARE(creates.first().first().toString(), QStringLiteral("Third"));
}

void MainWindowTests::svgMaskReuse() {
    UI::initializeResources();
    class CountingEngine final : public QIconEngine {
    public:
        explicit CountingEngine(int &requests) : requests_(&requests) {}
        QIconEngine *clone() const override { return new CountingEngine(*requests_); }
        void paint(QPainter *painter, const QRect &rect, QIcon::Mode mode, QIcon::State state) override {
            source_.paint(painter, rect, Qt::AlignCenter, mode, state);
        }
        QPixmap pixmap(const QSize &size, QIcon::Mode mode, QIcon::State state) override {
            ++*requests_;
            return source_.pixmap(size, 1.0, mode, state);
        }

    private:
        QIcon source_{QStringLiteral(":/OurPaint/Icons/DocumentTabs/Add.svg")};
        int *requests_;
    };

    UI::Detail::IconPixmapCache cache;
    int requests = 0;
    QIcon icon(new CountingEngine(requests));
    icon.setIsMask(true);
    const QSize size(24, 24);
    const auto load = [&](QColor color) { return cache.get(icon, size, 1.0, QIcon::Normal, QIcon::Off, color); };
    const auto blue = load(Qt::blue);
    QVERIFY(!blue.isNull());
    QCOMPARE(requests, 1);
    const auto red = load(Qt::red);
    QCOMPARE(requests, 1);
    QCOMPARE(load(Qt::blue).cacheKey(), blue.cacheKey());
    const auto center = size.width() / 2;
    QCOMPARE(blue.toImage().pixelColor(center, center).rgb(), QColor(Qt::blue).rgb());
    QCOMPARE(red.toImage().pixelColor(center, center).rgb(), QColor(Qt::red).rgb());
    QCOMPARE(red.toImage().pixelColor(center, center).alpha(), blue.toImage().pixelColor(center, center).alpha());
    QCOMPARE(red.toImage().pixelColor(0, 0).alpha(), 0);
    cache.paletteChanged();
    QVERIFY(cache.pixelBytes() > 0);
    UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Light);
    QVERIFY(!load(Qt::green).isNull());
    QCOMPARE(requests, 1);
    cache.clear();
    QCOMPARE(cache.pixelBytes(), 0);
    QVERIFY(!load(Qt::green).isNull());
    QCOMPARE(requests, 2);

    const QIcon svg = UI::buttonIcon(UI::ButtonName::NewDocumentTab);
    QVERIFY(svg.isMask());
    const QIcon logo(QStringLiteral(":/OurPaint/Icons/Logo/Logo.svg"));
    for (qreal dpr : {1.0, 1.25, 1.5, 2.0}) {
        for (const QColor &color : {QColor(Qt::red), QColor(27, 128, 99, 150)}) {
            auto expected = svg.pixmap(size, dpr);
            QVERIFY(!expected.isNull());
            {
                QPainter painter(&expected);
                painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
                painter.fillRect(expected.rect(), color);
            }
            const auto actual = cache.get(svg, size, dpr, QIcon::Normal, QIcon::Off, color);
            QCOMPARE(actual.devicePixelRatioF(), expected.devicePixelRatioF());
            QCOMPARE(actual.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied),
                     expected.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied));
            const auto artwork = cache.get(logo, size, dpr, QIcon::Normal, QIcon::Off, color);
            QVERIFY(!artwork.isNull());
            QCOMPARE(artwork.toImage(), logo.pixmap(size, dpr).toImage());
        }
    }
    QVERIFY(cache.pixelBytes() <= UI::Detail::IconPixmapCache::DEFAULT_BUDGET);
}

void MainWindowTests::themedSvgIcons() {
    UI::ToolButton add(UI::ButtonName::NewDocumentTab);
    UI::ToolButton logo(UI::ButtonName::EditorLogo);
    QVERIFY(add.icon().isMask());
    QVERIFY(!logo.icon().isMask());
    add.setIconSize(QSize(24, 24));
    add.setFixedSize(40, 40);
    UI::ActionSystem actions(&add);
    UI::FileMenu menu(actions, &add);
    const auto *open = actions.action(UI::ActionId::OpenDocumentFile);
    QVERIFY(open && open->icon().isMask());
    for (const auto variant : {UI::ThemeVariant::Main, UI::ThemeVariant::Dark, UI::ThemeVariant::Light, UI::ThemeVariant::Main}) {
        UI::AppTheme::applyTo(*qApp, variant);
        const auto &palette = UI::AppTheme::currentPalette();
        const auto *style = dynamic_cast<const UI::AppStyle *>(qApp->style());
        QVERIFY(style);
        for (const bool enabled : {true, false}) {
            add.setEnabled(enabled);
            const auto ink = enabled ? palette.primaryText : palette.disabledText;
            const auto verifyInk = [&](const QImage &icon) {
                bool found = false;
                for (int y = 0; y < icon.height(); ++y) {
                    for (int x = 0; x < icon.width(); ++x) {
                        auto pixel = icon.pixelColor(x, y);
                        if (pixel.alpha() > 220) {
                            found = true;
                            QVERIFY(qAbs(pixel.red() - ink.red()) <= 2);
                            QVERIFY(qAbs(pixel.green() - ink.green()) <= 2);
                            QVERIFY(qAbs(pixel.blue() - ink.blue()) <= 2);
                        }
                    }
                }
                QVERIFY(found);
            };
            for (const auto &icon : {add.icon(), open->icon(), UI::buttonIcon(UI::ButtonName::EditDocument)}) {
                QImage image(32, 32, QImage::Format_ARGB32_Premultiplied);
                image.fill(Qt::transparent);
                QPainter painter(&image);
                style->paintIcon(painter, image.rect(), icon, enabled);
                painter.end();
                verifyInk(image);
            }
            QImage frame(add.size(), QImage::Format_ARGB32_Premultiplied);
            frame.fill(Qt::transparent);
            add.render(&frame);
            const QColor middle = frame.pixelColor(20, 20);
            QVERIFY(qAbs(middle.red() - ink.red()) < 10 && qAbs(middle.green() - ink.green()) < 10 && qAbs(middle.blue() - ink.blue()) < 10);
        }
    }
}

void MainWindowTests::startPageIsVisibleOnLaunch() {
    UI::MainWindow window;
    window.show();

    QWidget *startPage = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::StartPage));
    QWidget *editorPage = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::EditorPage));

    QVERIFY(startPage);
    QVERIFY(editorPage);
    QTRY_VERIFY(startPage->isVisible());
    QVERIFY(editorPage->isHidden());
}

void MainWindowTests::frameCompletesWaitOnce() {
    UI::FirstFrameWaiter waiter;
    PendingRenderWindow render;
    QSignalSpy ready(&waiter, &UI::FirstFrameWaiter::ready);
    waiter.start(&render);
    auto *timer = waiter.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive());
    render.frameSwapped();
    QVERIFY(!waiter.isWaiting());
    QVERIFY(!timer->isActive());
    render.frameSwapped();
    QVERIFY(QMetaObject::invokeMethod(timer, "timeout"));
    QCOMPARE(ready.size(), 1);
}

void MainWindowTests::timeoutCompletesWaitOnce() {
    UI::FirstFrameWaiter waiter;
    PendingRenderWindow render;
    QSignalSpy ready(&waiter, &UI::FirstFrameWaiter::ready);
    waiter.start(&render);
    auto *timer = waiter.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive() && timer->isSingleShot());
    timer->start(0);
    QTRY_COMPARE(ready.size(), 1);
    QVERIFY(!waiter.isWaiting());
    render.frameSwapped();
    QCOMPARE(ready.size(), 1);
}

void MainWindowTests::cancelledWaitStaysSilent() {
    UI::FirstFrameWaiter waiter;
    PendingRenderWindow render;
    QSignalSpy ready(&waiter, &UI::FirstFrameWaiter::ready);
    waiter.start(&render);
    auto *timer = waiter.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive());
    waiter.cancel();
    QVERIFY(!waiter.isWaiting());
    QVERIFY(!timer->isActive());
    render.frameSwapped();
    QVERIFY(QMetaObject::invokeMethod(timer, "timeout"));
    QCOMPARE(ready.size(), 0);
}

void MainWindowTests::destroyedRenderCancelsWait() {
    UI::FirstFrameWaiter waiter;
    QSignalSpy ready(&waiter, &UI::FirstFrameWaiter::ready);
    QSignalSpy lost(&waiter, &UI::FirstFrameWaiter::renderDestroyed);
    {
        PendingRenderWindow render;
        waiter.start(&render);
        QVERIFY(waiter.isWaiting());
    }
    QVERIFY(!waiter.isWaiting());
    QCOMPARE(lost.size(), 1);
    QCOMPARE(ready.size(), 0);
}

void MainWindowTests::replacementIgnoresOldFrames() {
    UI::FirstFrameWaiter waiter;
    PendingRenderWindow replacement;
    QSignalSpy ready(&waiter, &UI::FirstFrameWaiter::ready);
    QSignalSpy lost(&waiter, &UI::FirstFrameWaiter::renderDestroyed);
    {
        PendingRenderWindow previous;
        waiter.start(&previous);
        waiter.start(&replacement);
        previous.frameSwapped();
    }
    QVERIFY(waiter.isWaiting());
    QCOMPARE(ready.size(), 0);
    QCOMPARE(lost.size(), 0);
    replacement.frameSwapped();
    QCOMPARE(ready.size(), 1);
}

void MainWindowTests::frameBeforePageTransition() {
    UI::MainWindow window;
    window.show();
    auto *render = new PendingRenderWindow;
    window.setMainEditorWindowRender(render);
    QSignalSpy ready(&window, &UI::MainWindow::notificationPresentationReady);
    window.showEditorPage();
    render->frameSwapped();
    QVERIFY(!window.isNotificationPresentationReady());
    QCOMPARE(ready.size(), 0);
    QTRY_COMPARE(ready.size(), 1);
    QVERIFY(window.isNotificationPresentationReady());
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::returnToStartCancelsWait() {
    UI::MainWindow window;
    auto *render = new PendingRenderWindow;
    window.setMainEditorWindowRender(render);
    window.showEditorPage();
    QSignalSpy ready(&window, &UI::MainWindow::notificationPresentationReady);
    window.showStartPage();
    render->frameSwapped();
    auto *start = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::StartPage));
    QVERIFY(start);
    QTRY_VERIFY(start->isVisible() && window.windowOpacity() == 1.0);
    QCOMPARE(ready.size(), 1);

    // The second entrance switches pages asynchronously. The frame can arrive first.
    window.showEditorPage();
    render->frameSwapped();
    QVERIFY(!window.isNotificationPresentationReady());
    QTRY_COMPARE(ready.size(), 2);
    QVERIFY(start->isHidden());
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::replacementRevealsPendingEditor() {
    UI::MainWindow window;
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, QStringLiteral("test.ourpaint"), QStringLiteral("Test drawing")};
    QSignalSpy ready(&window, &UI::MainWindow::notificationPresentationReady);
    window.setMainEditorWindowRender(new PendingRenderWindow);
    window.showDocument(document);
    QCOMPARE(window.windowOpacity(), 0.0);
    QVERIFY(!window.isNotificationPresentationReady());
    QPointer<QTimer> timer = window.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive());

    window.setMainEditorWindowRender(new QWindow);
    window.showDocument(document);
    QVERIFY(timer && !timer->isActive());
    QVERIFY(QMetaObject::invokeMethod(timer, "timeout"));
    QTRY_VERIFY(window.isNotificationPresentationReady());
    QCOMPARE(window.windowOpacity(), 1.0);
    QCOMPARE(ready.size(), 1);
}

void MainWindowTests::replacementDiscardsQueuedTimeout() {
    UI::MainWindow window;
    window.setMainEditorWindowRender(new PendingRenderWindow);
    window.showEditorPage();
    auto *previous = window.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(previous && previous->isActive());
    QVERIFY(QMetaObject::invokeMethod(previous, "timeout", Qt::QueuedConnection));

    auto *replacement = new PendingRenderWindow;
    window.setMainEditorWindowRender(replacement);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::MetaCall);
    const auto timers = window.findChildren<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(std::any_of(timers.cbegin(), timers.cend(), [](const QTimer *timer) { return timer->isActive(); }));
    QVERIFY(!window.isNotificationPresentationReady());
    replacement->frameSwapped();
    QTRY_VERIFY(window.isNotificationPresentationReady());
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::replacementDuringRevealWaitsForNewFrame() {
    UI::MainWindow window;
    auto *previous = new PendingRenderWindow;
    window.setMainEditorWindowRender(previous);
    window.showEditorPage();
    QSignalSpy ready(&window, &UI::MainWindow::notificationPresentationReady);
    previous->frameSwapped();
    QVERIFY(!window.isNotificationPresentationReady());

    auto *replacement = new PendingRenderWindow;
    window.setMainEditorWindowRender(replacement);
    auto *waiter = window.findChild<UI::FirstFrameWaiter *>(UI::ObjectName::FIRST_FRAME_WAITER);
    QVERIFY(waiter && waiter->isWaiting());
    QCOMPARE(window.windowOpacity(), 0.0);
    QVERIFY(!window.isNotificationPresentationReady());
    replacement->frameSwapped();
    QTRY_COMPARE(ready.size(), 1);
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::readyRenderReleasesWaitWithoutReopening() {
    UI::MainWindow window;
    window.setMainEditorWindowRender(new PendingRenderWindow);
    window.showEditorPage();
    QPointer<QTimer> timer = window.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive());
    window.setMainEditorWindowRender(new QWindow);
    QVERIFY(!timer || !timer->isActive());
    QTRY_VERIFY(window.isNotificationPresentationReady());
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::approvedCloseBlocksNotifications() {
    UI::MainWindow window;
    window.showEditorPage();
    QTRY_VERIFY(window.isNotificationPresentationReady());
    window.approveClose();
    QVERIFY(!window.isNotificationPresentationReady());
    QTRY_VERIFY(!window.isVisible());
    QVERIFY(!window.isNotificationPresentationReady());
}

void MainWindowTests::approvedCloseSurvivesFirstFrame_data() {
    QTest::addColumn<bool>("timeout");
    QTest::newRow("late frame") << false;
    QTest::newRow("late timeout") << true;
}

void MainWindowTests::approvedCloseSurvivesFirstFrame() {
    QFETCH(bool, timeout);
    UI::MainWindow window;
    auto *render = new PendingRenderWindow;
    window.setMainEditorWindowRender(render);
    window.showEditorPage();
    QPointer<QTimer> timer = window.findChild<QTimer *>(UI::ObjectName::FIRST_FRAME_TIMEOUT);
    QVERIFY(timer && timer->isActive());
    QSignalSpy closed(&window, &UI::MainWindow::editorWindowClosed);
    QSignalSpy ready(&window, &UI::MainWindow::notificationPresentationReady);
    connect(&window, &UI::MainWindow::closeRequested, &window, &UI::MainWindow::approveClose);
    window.close();
    if (timeout) {
        QVERIFY(QMetaObject::invokeMethod(timer, "timeout"));
    } else {
        render->frameSwapped();
    }
    QTRY_COMPARE(closed.size(), 1);
    QVERIFY(!window.isVisible());
    QVERIFY(!timer || !timer->isActive());
    QCOMPARE(ready.size(), 0);
}

void MainWindowTests::rejectedCloseAllowsFirstFrame() {
    UI::MainWindow window;
    auto *render = new PendingRenderWindow;
    window.setMainEditorWindowRender(render);
    window.showEditorPage();
    QVERIFY(!window.close());
    render->frameSwapped();
    QTRY_VERIFY(window.isNotificationPresentationReady());
    QVERIFY(window.isVisible());
    QCOMPARE(window.windowOpacity(), 1.0);
}

void MainWindowTests::editorShowsDocumentTab() {
    UI::MainWindow window;
    window.show();

    const UI::DocumentInfo document{TEST_DOCUMENT_ID, QStringLiteral("test.ourpaint"), QStringLiteral("Test drawing")};
    const auto size = window.size();
    window.showDocument(document);
    const auto fadeName = QStringLiteral("ui.window.firstEditorFade");
    // Expose an opaque page immediately, while keeping readiness asynchronous.
    QVERIFY(!window.findChild<QPropertyAnimation *>(fadeName));
    auto *startPage = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::StartPage));
    QVERIFY(startPage && startPage->isHidden());
    QVERIFY(!window.isNotificationPresentationReady());
    QTRY_VERIFY(window.isNotificationPresentationReady());
    QVERIFY(!window.findChild<QPropertyAnimation *>(fadeName));
    QCOMPARE(window.size(), size);

    auto *editorPage = window.findChild<UI::EditorPage *>(UI::objectNameFor(UI::WidgetName::EditorPage));
    QVERIFY(editorPage);
    QTRY_VERIFY(editorPage->isVisible());

    auto *tabsPanel = editorPage->findChild<UI::TabPanelWidget *>(UI::objectNameFor(UI::WidgetName::DocumentTabs));
    QVERIFY(tabsPanel);

    const auto tabs = tabsPanel->findChildren<UI::DocumentTabWidget *>();
    QCOMPARE(tabs.size(), 1);
    QCOMPARE(tabs.constFirst()->document().id, TEST_DOCUMENT_ID);
    QCOMPARE(tabs.constFirst()->title(), document.name);
    QVERIFY(tabs.constFirst()->isActive());
}

void MainWindowTests::toolShortcutsFollowPage() {
    UI::MainWindow window;
    UI::SettingsData settings;
    settings.setSnapEnabled(true);
    window.setSettings(settings);
    window.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")});
    QVERIFY(QTest::qWaitForWindowActive(&window));
    QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
    QLineEdit input(&window);
    input.show();
    const auto verifyTextInput = [&]() {
        input.clear();
        input.setFocus();
        QTRY_VERIFY(input.hasFocus());
        QTest::keyClick(&input, Qt::Key_1);
        QCOMPARE(input.text(), QStringLiteral("1"));
        QCOMPARE(requests.size(), 0);
        window.setFocus();
        QTRY_VERIFY(!input.hasFocus());
    };

    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    verifyTextInput();
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 1);
    const auto sketch = requests.takeFirst().first().value<UI::ActionRequest>();
    QCOMPARE(sketch.id, UI::ActionId::ActivateSketchAction);
    const auto *action = std::get_if<UI::SketchAction>(&sketch.payload);
    QVERIFY(action && *action == UI::SketchAction{UI::ConstraintType::Distance});

    window.setSketchActionsEnabled({UI::ConstraintType::Distance}, false);
    auto *snapButton = window.findChild<QToolButton *>(UI::objectNameFor(UI::WidgetName::ConstraintNavigationButton));
    QVERIFY(snapButton);
    snapButton->click();
    verifyTextInput();
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 1);
    const auto snap = requests.takeFirst().first().value<UI::ActionRequest>();
    QCOMPARE(snap.id, UI::ActionId::ToggleCoincidentSnapTool);
    const auto *enabled = std::get_if<bool>(&snap.payload);
    QVERIFY(enabled && !*enabled);

    settings.setSnapEnabled(false);
    window.setSettings(settings);
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 0);
    settings.setSnapEnabled(true);
    window.setSettings(settings);
    window.setToolNavigationPage(UI::ToolStackPage::Appearance);
    QTest::keyClick(&window, Qt::Key_1);
    QTest::keyClick(&window, Qt::Key_2);
    QCOMPARE(requests.size(), 0);
    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 0);
}

void MainWindowTests::diameterShortcutFollowsPageAndAvailability() {
    UI::UIManager manager;
    UI::SettingsData settings;
    settings.setSnapEnabled(true);
    manager.setSettings(settings);
    manager.setSnapToolActive(UI::SnapTool::Midpoint, false);
    manager.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")});
    auto *window = topLevelWindow<UI::MainWindow>();
    QVERIFY(window);
    QVERIFY(QTest::qWaitForWindowActive(window));

    const auto diameter = UI::ConstraintType::Diameter;
    auto *diameterEntry = window->findChild<QAction *>(UI::objectNameFor(diameter));
    QVERIFY(diameterEntry);
    QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
    const auto expectDiameter = [&]() {
        QCOMPARE(requests.size(), 1);
        const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::ActivateSketchAction);
        const auto *action = std::get_if<UI::SketchAction>(&request.payload);
        QVERIFY(action && *action == UI::SketchAction{diameter});
    };
    const auto expectMidpoint = [&](const bool expected) {
        QCOMPARE(requests.size(), 1);
        const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::ToggleMidpointSnapTool);
        const auto *enabled = std::get_if<bool>(&request.payload);
        QVERIFY(enabled);
        QCOMPARE(*enabled, expected);
    };
    const auto pressFive = [window] { QTest::keyClick(window, Qt::Key_5); };

    manager.setToolNavigationPage(UI::ToolStackPage::Sketching);
    QVERIFY(diameterEntry->isEnabled());
    pressFive();
    expectDiameter();
    diameterEntry->trigger();
    expectDiameter();

    QLineEdit input(window);
    input.show();
    input.setFocus();
    QTRY_VERIFY(input.hasFocus());
    QTest::keyClick(&input, Qt::Key_5);
    QCOMPARE(input.text(), QStringLiteral("5"));
    QCOMPARE(requests.size(), 0);
    window->setFocus();
    QTRY_VERIFY(!input.hasFocus());

    manager.setToolNavigationPage(UI::ToolStackPage::Snap);
    pressFive();
    expectMidpoint(true);

    manager.setToolNavigationPage(UI::ToolStackPage::Sketching);
    pressFive();
    expectDiameter();

    manager.setSketchActionsEnabled({diameter}, false);
    QVERIFY(!diameterEntry->isEnabled());
    diameterEntry->trigger();
    pressFive();
    QCOMPARE(requests.size(), 0);
    manager.setToolNavigationPage(UI::ToolStackPage::Snap);
    pressFive();
    expectMidpoint(false);
    manager.setToolNavigationPage(UI::ToolStackPage::Sketching);
    pressFive();
    QCOMPARE(requests.size(), 0);

    manager.setSketchActionsEnabled({diameter}, true);
    QVERIFY(diameterEntry->isEnabled());
    pressFive();
    expectDiameter();
}

void MainWindowTests::hiddenEditorDisablesToolShortcuts() {
    UI::MainWindow window;
    UI::SettingsData settings;
    settings.setSnapEnabled(true);
    window.setSettings(settings);
    window.showEditorPage();
    QVERIFY(QTest::qWaitForWindowActive(&window));
    auto *actions = window.findChild<UI::ActionSystem *>();
    auto *editor = window.findChild<UI::EditorPage *>();
    QVERIFY(actions && editor);
    QSignalSpy requests(actions, &UI::ActionSystem::actionRequested);
    window.setToolNavigationPage(UI::ToolStackPage::Snap);
    window.showStartPage();
    QTRY_VERIFY(editor->isHidden());
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 0);
    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 0);
}

void MainWindowTests::undoRedoShortcutsAreOptIn() {
    class KeyProbe final : public QWidget {
    public:
        using QWidget::QWidget;
        int presses{0};

    protected:
        void keyPressEvent(QKeyEvent *event) override {
            if (event->key() != Qt::Key_Control && event->key() != Qt::Key_Meta && event->key() != Qt::Key_Shift) {
                ++presses;
            }
            event->accept();
        }
    };

    UI::UIManager manager;
    manager.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")});
    auto *main = topLevelWindow<UI::MainWindow>();
    QVERIFY(main);
    QVERIFY(QTest::qWaitForWindowActive(main));
    auto *actions = main->findChild<UI::ActionSystem *>();
    QVERIFY(actions);
    auto *undo = actions->action(UI::ActionId::Undo);
    auto *redo = actions->action(UI::ActionId::Redo);
    QVERIFY(undo && redo);
    manager.setUndoRedoEnabled(TEST_DOCUMENT_ID, true, true);
    QVERIFY(undo->isEnabled() && redo->isEnabled());
    QVERIFY(undo->shortcuts().isEmpty() && redo->shortcuts().isEmpty());
    const QKeySequence undoBinding(QKeySequence::Undo);
    const QKeySequence redoBinding(QKeySequence::Redo);
    QVERIFY(undo->toolTip().contains(undoBinding.toString(QKeySequence::NativeText)));
    QVERIFY(redo->toolTip().contains(redoBinding.toString(QKeySequence::NativeText)));
    QToolButton button(main);
    actions->bindButton(UI::ActionId::Undo, button);
    QVERIFY(button.toolTip().contains(undoBinding.toString(QKeySequence::NativeText)));

    QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
    KeyProbe probe(main);
    probe.setFocusPolicy(Qt::StrongFocus);
    probe.show();
    probe.setFocus();
    QTRY_VERIFY(probe.hasFocus());
    const auto press = [&probe](const QKeySequence &sequence) { QTest::keyClick(&probe, sequence[0].key(), sequence[0].keyboardModifiers()); };
    press(undoBinding);
    press(redoBinding);
    QCOMPARE(probe.presses, 2);
    QCOMPARE(requests.size(), 0);

    button.click();
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests.takeFirst().first().value<UI::ActionRequest>().id, UI::ActionId::Undo);

    manager.setUndoRedoShortcutsEnabled(true);
    QVERIFY(undo->shortcuts().contains(undoBinding));
    QVERIFY(redo->shortcuts().contains(redoBinding));
    QVERIFY(redo->shortcuts().contains(QKeySequence(QStringLiteral("Ctrl+Shift+Z"))));
    press(undoBinding);
    press(redoBinding);
    QCOMPARE(probe.presses, 2);
    QCOMPARE(requests.size(), 2);
    QCOMPARE(requests.takeFirst().first().value<UI::ActionRequest>().id, UI::ActionId::Undo);
    QCOMPARE(requests.takeFirst().first().value<UI::ActionRequest>().id, UI::ActionId::Redo);

    manager.setUndoRedoShortcutsEnabled(false);
    QVERIFY(undo->shortcuts().isEmpty() && redo->shortcuts().isEmpty());
    press(undoBinding);
    QCOMPARE(probe.presses, 3);
    QCOMPARE(requests.size(), 0);
    QVERIFY(button.toolTip().contains(undoBinding.toString(QKeySequence::NativeText)));

    constexpr UI::DocumentID LIGHT_DOCUMENT_ID = 2;
    constexpr UI::DocumentID SECOND_LIGHT_DOCUMENT_ID = 3;
    auto *light = openNewLightEditor(manager, {LIGHT_DOCUMENT_ID, {}, QStringLiteral("Light drawing")});
    QVERIFY(light);
    auto *lightActions = light->findChild<UI::ActionSystem *>();
    QVERIFY(lightActions);
    QVERIFY(lightActions->action(UI::ActionId::Undo)->shortcuts().isEmpty());
    manager.setUndoRedoShortcutsEnabled(true);
    QVERIFY(lightActions->action(UI::ActionId::Undo)->shortcuts().contains(undoBinding));
    auto *secondLight = openNewLightEditor(manager, {SECOND_LIGHT_DOCUMENT_ID, {}, QStringLiteral("Second light drawing")});
    QVERIFY(secondLight);
    auto *secondActions = secondLight->findChild<UI::ActionSystem *>();
    QVERIFY(secondActions);
    QVERIFY(secondActions->action(UI::ActionId::Redo)->shortcuts().contains(redoBinding));
    manager.setUndoRedoShortcutsEnabled(false);
    QVERIFY(lightActions->action(UI::ActionId::Undo)->shortcuts().isEmpty());
    QVERIFY(secondActions->action(UI::ActionId::Redo)->shortcuts().isEmpty());
}

void MainWindowTests::shortcutSettersPreserveBindings() {
    static_assert(UI::ToolStackPage::Constraints == UI::ToolStackPage::Snap);
    QWidget scope;
    UI::ActionSystem actions(&scope);
    auto *snap = actions.action(UI::ActionId::ToggleCoincidentSnapTool);
    auto *distance = actions.findChild<QAction *>(QStringLiteral("ui.tool.constraint.distance.shortcut"));
    QVERIFY(snap && distance);
    QCOMPARE(snap->objectName(), QStringLiteral("ui.action.snapTool.coincident"));
    QCOMPARE(snap->shortcut(), QKeySequence(Qt::Key_1));
    QCOMPARE(distance->shortcut(), QKeySequence(Qt::Key_1));

    actions.setConstraintShortcutsEnabled(false);
    actions.setSketchingShortcutsEnabled(true);
    QVERIFY(!snap->isEnabled() && distance->isEnabled());
    actions.setSketchingShortcutsEnabled(false);
    actions.setConstraintShortcutsEnabled(true);
    QVERIFY(snap->isEnabled() && !distance->isEnabled());
}

void MainWindowTests::distanceRespectsAvailability() {
    UI::MainWindow window;
    window.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")});
    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    QVERIFY(QTest::qWaitForWindowActive(&window));
    const auto distance = UI::ConstraintType::Distance;
    const auto name = UI::objectNameFor(distance);
    auto *button = window.findChild<UI::ConstraintMenuButton *>(name);
    QVERIFY(button);
    auto *entry = button->findChild<QAction *>(name);
    QVERIFY(entry);
    QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
    const auto expectCommand = [&](UI::ConstraintType type) {
        QCOMPARE(requests.size(), 1);
        const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::ActivateSketchAction);
        const auto *action = std::get_if<UI::SketchAction>(&request.payload);
        QVERIFY(action && *action == UI::SketchAction{type});
    };
    const auto tryDisabledDistance = [&]() {
        QVERIFY(!entry->isEnabled());
        button->click();
        QCOMPARE(requests.size(), 0);
        entry->trigger();
        QCOMPARE(requests.size(), 0);
        QTest::keyClick(&window, Qt::Key_1);
        QCOMPARE(requests.size(), 0);
    };

    QTest::keyClick(&window, Qt::Key_1);
    expectCommand(distance);
    window.setSketchActionsEnabled({distance}, false);
    tryDisabledDistance();

    QLineEdit input(&window);
    input.show();
    input.setFocus();
    QTRY_VERIFY(input.hasFocus());
    QTest::keyClick(&input, Qt::Key_1);
    QCOMPARE(input.text(), QStringLiteral("1"));
    window.setFocus();
    QTRY_VERIFY(!input.hasFocus());
    tryDisabledDistance();

    window.setToolNavigationPage(UI::ToolStackPage::Appearance);
    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    tryDisabledDistance();
    window.setToolNavigationPage(UI::ToolStackPage::Appearance);
    window.setSketchActionsEnabled({distance}, true);
    QTest::keyClick(&window, Qt::Key_1);
    QCOMPARE(requests.size(), 0);
    window.setSketchActionsEnabled({distance}, false);
    window.setToolNavigationPage(UI::ToolStackPage::Sketching);
    tryDisabledDistance();
    QTest::keyClick(&window, Qt::Key_2);
    expectCommand(UI::ConstraintType::HorizontalDistance);

    window.setSketchActionsEnabled({distance}, true);
    QTest::keyClick(&window, Qt::Key_1);
    expectCommand(distance);
    button->click();
    expectCommand(distance);
    entry->trigger();
    expectCommand(distance);
}

void MainWindowTests::stepSettingsStayIndependent() {
    using UI::SettingsField;
    using UI::WidgetName;
    constexpr int INITIAL_GRID_STEP = 3;
    constexpr int INITIAL_SNAP_STEP = 7;
    constexpr int EDITED_GRID_STEP = 9;
    constexpr int EDITED_SNAP_STEP = 12;

    UI::SettingsPanel panel;
    QSignalSpy changes(&panel, &UI::SettingsPanel::settingChanged);
    UI::SettingsData expected;
    expected.setGridEnabled(true);
    expected.setSnapEnabled(true);
    expected.setGridStep(INITIAL_GRID_STEP);
    expected.setSnapStep(INITIAL_SNAP_STEP);
    panel.setSettings(expected);
    QVERIFY(changes.isEmpty());

    const auto pageName = UI::objectNameFor(WidgetName::SettingsSnapPage);
    QVERIFY(!panel.findChild<QWidget *>(pageName));
    auto *generalButton = panel.findChild<QPushButton *>(UI::objectNameFor(WidgetName::SettingsGeneralCategoryButton));
    auto *snapButton = panel.findChild<QPushButton *>(UI::objectNameFor(WidgetName::SettingsSnapCategoryButton));
    QVERIFY(generalButton && snapButton);
    QTest::keyClick(snapButton, Qt::Key_Space);
    auto *page = panel.findChild<QWidget *>(pageName);
    QVERIFY(page);
    generalButton->click();
    snapButton->click();
    QCOMPARE(panel.findChildren<QWidget *>(pageName).size(), 1);
    QCOMPARE(panel.findChild<QWidget *>(pageName), page);
    QVERIFY(changes.isEmpty());
    auto *grid = panel.findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsGridStepControls));
    auto *snap = panel.findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsSnapStepControls));
    QVERIFY(grid && snap);
    auto *gridSlider = grid->findChild<QSlider *>(UI::objectNameFor(WidgetName::SettingsGridStepSlider));
    auto *gridInput = grid->findChild<QDoubleSpinBox *>(UI::objectNameFor(WidgetName::SettingsGridStepInput));
    auto *snapSlider = snap->findChild<QSlider *>(UI::objectNameFor(WidgetName::SettingsSnapStepSlider));
    auto *snapInput = snap->findChild<QDoubleSpinBox *>(UI::objectNameFor(WidgetName::SettingsSnapStepInput));
    QVERIFY(gridSlider && gridInput && snapSlider && snapInput);
    QVERIFY(gridSlider->property("uiSettingsSlider").toBool() && snapSlider->property("uiSettingsSlider").toBool());
    QVERIFY(gridInput->property("uiSettingsInput").toBool() && snapInput->property("uiSettingsInput").toBool());

    const auto verifySteps = [&]() {
        QVERIFY(panel.getSettings() == expected);
        QCOMPARE(gridSlider->value(), qRound(expected.gridStep()));
        QCOMPARE(gridInput->value(), expected.gridStep());
        QCOMPARE(snapSlider->value(), qRound(expected.snapStep()));
        QCOMPARE(snapInput->value(), expected.snapStep());
    };
    const auto verifyChange = [&](const SettingsField field) {
        QCOMPARE(changes.size(), 1);
        const auto change = changes.takeFirst();
        QCOMPARE(change.first().value<UI::SettingsCategory>(), UI::SettingsCategory::Snap);
        QCOMPARE(change.at(1).value<SettingsField>(), field);
        QCOMPARE(change.last(), expected.value(field));
        verifySteps();
    };
    verifySteps();
    expected.setGridStep(EDITED_GRID_STEP);
    gridInput->setValue(EDITED_GRID_STEP);
    verifyChange(SettingsField::GridStep);
    expected.setSnapStep(EDITED_SNAP_STEP);
    snapSlider->setValue(EDITED_SNAP_STEP);
    verifyChange(SettingsField::SnapStep);
    expected.setGridStep(INITIAL_GRID_STEP);
    gridSlider->setValue(INITIAL_GRID_STEP);
    verifyChange(SettingsField::GridStep);
    expected.setSnapStep(INITIAL_SNAP_STEP);
    snapInput->setValue(INITIAL_SNAP_STEP);
    verifyChange(SettingsField::SnapStep);
}

void MainWindowTests::stepControlsKeepLabelsAndToggles() {
    using UI::TextId;
    using UI::WidgetName;
    UI::SettingsPanel panel;
    auto *category = panel.findChild<QPushButton *>(UI::objectNameFor(WidgetName::SettingsSnapCategoryButton));
    QVERIFY(category);
    category->click();
    auto *grid = panel.findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsGridStepCard));
    auto *snap = panel.findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsSnapStepCard));
    QVERIFY(grid && snap);
    auto *gridToggle = grid->findChild<QCheckBox *>(UI::objectNameFor(WidgetName::SettingsGridCheckBox));
    auto *snapToggle = snap->findChild<QCheckBox *>(UI::objectNameFor(WidgetName::SettingsSnapCheckBox));
    auto *gridLabel = grid->findChild<QLabel *>(UI::objectNameFor(WidgetName::SettingsGridStepLabel));
    auto *snapLabel = snap->findChild<QLabel *>(UI::objectNameFor(WidgetName::SettingsSnapStepLabel));
    auto *gridControls = grid->findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsGridStepControls));
    auto *snapControls = snap->findChild<QWidget *>(UI::objectNameFor(WidgetName::SettingsSnapStepControls));
    QVERIFY(gridToggle && snapToggle && gridLabel && snapLabel && gridControls && snapControls);
    QCOMPARE(gridToggle->text(), UI::TranslationManager::translatedText(TextId::SettingsGrid));
    QCOMPARE(snapToggle->text(), UI::TranslationManager::translatedText(TextId::SettingsSnap));
    QCOMPARE(gridLabel->text(), UI::TranslationManager::translatedText(TextId::SettingsGridStep));
    QCOMPARE(snapLabel->text(), UI::TranslationManager::translatedText(TextId::SettingsSnapStep));

    gridToggle->setChecked(true);
    QVERIFY(panel.getSettings().gridEnabled() && !panel.getSettings().snapEnabled());
    QVERIFY(gridControls->isEnabled() && !snapControls->isEnabled());
    snapToggle->setChecked(true);
    gridToggle->setChecked(false);
    QVERIFY(!panel.getSettings().gridEnabled() && panel.getSettings().snapEnabled());
    QVERIFY(!gridControls->isEnabled() && snapControls->isEnabled());
}

void MainWindowTests::mainRenderWindowLifetime() {
    UI::UIManager manager;
    QPointer<QWindow> original = new QWindow;
    manager.setMainEditorWindowRender(original.data());
    QVERIFY(!original.isNull());

    QPointer<QWindow> replacement = new QWindow;
    manager.setMainEditorWindowRender(replacement.data());
    QTRY_VERIFY(original.isNull());
    QVERIFY(!replacement.isNull());

    manager.clearMainEditorRender();
    QTRY_VERIFY(replacement.isNull());
}

void MainWindowTests::lightEditorRenderWindowLifetime() {
    UI::UIManager manager;
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, QStringLiteral("test.ourpaint"), QStringLiteral("Test drawing")};
    QPointer<QWindow> render = new QWindow;
    manager.createAndShowLightEditorWindowWithRenderWindow(document, render.data());
    QVERIFY(!render.isNull());

    QPointer<QWindow> replacement = new QWindow;
    manager.createAndShowLightEditorWindowWithRenderWindow(document, replacement.data());
    QTRY_VERIFY(render.isNull());
    QVERIFY(!replacement.isNull());

    manager.closeLightEditorWindow(document.id);
    QTRY_VERIFY(replacement.isNull());
}

void MainWindowTests::rejectedLightEditorReleasesRender() {
    UI::UIManager manager;
    const UI::DocumentInfo invalidDocument{};
    QPointer<QWindow> render = new QWindow;
    manager.createAndShowLightEditorWindowWithRenderWindow(invalidDocument, render.data());
    QVERIFY(render.isNull());
    const auto windows = QApplication::topLevelWidgets();
    for (const auto *window : windows) {
        QVERIFY(window->objectName() != UI::objectNameFor(UI::WidgetName::LightEditorWindow));
    }
}

void MainWindowTests::lightEditorActionsFollowDocument() {
    UI::UIManager manager;
    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    const UI::DocumentInfo first{TEST_DOCUMENT_ID, {}, QStringLiteral("A")};
    const UI::DocumentInfo second{OTHER_DOCUMENT_ID, {}, QStringLiteral("B")};
    auto *firstWindow = openNewLightEditor(manager, first);
    auto *secondWindow = openNewLightEditor(manager, second);
    QVERIFY(firstWindow && secondWindow);
    auto *firstActions = firstWindow->findChild<UI::ActionSystem *>();
    auto *secondActions = secondWindow->findChild<UI::ActionSystem *>();
    QVERIFY(firstActions && secondActions);
    QSignalSpy requests(&manager, &UI::UIManager::actionRequested);

    for (auto *actions : {firstActions, secondActions}) {
        auto *save = actions->action(UI::ActionId::SaveDocument);
        QVERIFY(save);
        save->trigger();
        verifyDocumentAction(requests, UI::ActionId::SaveDocument, actions == firstActions ? first.id : second.id);

        const UI::SketchAction distance{UI::ConstraintType::Distance};
        actions->dispatch({UI::ActionId::ActivateSketchAction, distance});
        QCOMPARE(requests.size(), 1);
        const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::ActivateSketchAction);
        const auto *sketch = std::get_if<UI::DocumentSketchPayload>(&request.payload);
        QVERIFY(sketch);
        QCOMPARE(sketch->documentId, actions == firstActions ? first.id : second.id);
        QVERIFY(sketch->action == distance);
    }

    firstActions->dispatch({UI::ActionId::ExportPng, {}});
    verifyDocumentAction(requests, UI::ActionId::ExportPng, first.id);
    firstActions->dispatch({UI::ActionId::SaveDocument, second.id});
    verifyDocumentAction(requests, UI::ActionId::SaveDocument, second.id);

    const auto windowCount = QApplication::topLevelWidgets().size();
    manager.createAndShowLightEditorWindowWithRenderWindow(first, new QWindow);
    QCOMPARE(QApplication::topLevelWidgets().size(), windowCount);
    firstActions->dispatch({UI::ActionId::Undo, {}});
    verifyDocumentAction(requests, UI::ActionId::Undo, first.id);
    QVERIFY(requests.isEmpty());
}

void MainWindowTests::reopenedLightEditorRoutesOnce() {
    UI::UIManager manager;
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")};
    QPointer<UI::LightEditorWindow> original = openNewLightEditor(manager, document);
    QVERIFY(original);
    QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
    QSignalSpy closed(&manager, &UI::UIManager::lightEditorClosed);

    manager.closeLightEditorWindow(document.id);
    QVERIFY(original && original->isClosing());
    auto *replacement = openNewLightEditor(manager, document);
    QVERIFY(replacement);
    QTRY_VERIFY(original.isNull());
    QCOMPARE(closed.size(), 0);
    QVERIFY(requests.isEmpty());

    const auto windowCount = QApplication::topLevelWidgets().size();
    manager.createAndShowLightEditorWindowWithRenderWindow(document, new QWindow);
    QCOMPARE(QApplication::topLevelWidgets().size(), windowCount);
    auto *actions = replacement->findChild<UI::ActionSystem *>();
    QVERIFY(actions);
    auto *returnToMain = actions->action(UI::ActionId::ReturnDocumentToMain);
    QVERIFY(returnToMain);
    returnToMain->trigger();
    verifyDocumentAction(requests, UI::ActionId::ReturnDocumentToMain, document.id);
    QVERIFY(requests.isEmpty());

    QPointer<UI::LightEditorWindow> current(replacement);
    manager.closeLightEditorWindow(document.id);
    manager.closeLightEditorWindow(document.id);
    QTRY_VERIFY(current.isNull());
    QCOMPARE(closed.size(), 1);
    QCOMPARE(closed.takeFirst().at(0).toULongLong(), document.id);
}

void MainWindowTests::dialogsFollowDocumentWindow() {
    UI::UIManager manager;
    manager.showStartPage();
    auto *mainWindow = topLevelWindow<UI::MainWindow>();
    QVERIFY(mainWindow);

    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("Detached")};
    manager.createAndShowLightEditorWindowWithRenderWindow(document, new QWindow);
    QPointer<UI::LightEditorWindow> light = topLevelWindow<UI::LightEditorWindow>();
    QVERIFY(light && !light->isClosing());
    verifyDocumentDialogs(manager, document, light);

    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    verifyDocumentDialogs(manager, {OTHER_DOCUMENT_ID, {}, QStringLiteral("Missing")}, mainWindow);

    manager.closeLightEditorWindow(document.id);
    QVERIFY(light && light->isClosing());
    verifyDocumentDialogs(manager, document, mainWindow);
    QTRY_VERIFY(light.isNull());
    verifyDocumentDialogs(manager, document, mainWindow);
}

void MainWindowTests::dialogsRejectInvalidOrDuplicateRequests() {
    UI::UIManager manager;
    manager.showStartPage();
    verifyDialogsBlocked(manager, {});

    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")};
    QVERIFY(manager.showUnsavedChanges(document));
    QVERIFY(QApplication::activeModalWidget());
    verifyDialogsBlocked(manager, document);
}

void MainWindowTests::downloadDialogOutcomes() {
    UI::UIManager manager;
    manager.showStartPage();
    const UI::DocumentInfo first{TEST_DOCUMENT_ID, {}, QStringLiteral("A")};
    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    const UI::DocumentInfo second{OTHER_DOCUMENT_ID, {}, QStringLiteral("B")};
    QSignalSpy confirmed(&manager, &UI::UIManager::documentDownloadConfirmed);
    QSignalSpy cancelled(&manager, &UI::UIManager::documentDownloadCancelled);
    QSignalSpy unsaved(&manager, &UI::UIManager::unsavedChangesChoice);

    QVERIFY(manager.showDownloadDialog(first));
    clickModalButton(QStringLiteral("ui.dialog.cancel"));
    QCOMPARE(unsaved.size(), 0);
    QCOMPARE(confirmed.size(), 0);
    QCOMPARE(cancelled.size(), 1);
    QCOMPARE(cancelled.takeFirst().at(0).toULongLong(), first.id);

    QVERIFY(manager.showDownloadDialog(second));
    clickModalButton(QStringLiteral("ui.dialog.downloadDocument"));
    QCOMPARE(confirmed.size(), 1);
    QCOMPARE(confirmed.takeFirst().at(0).toULongLong(), second.id);
    QCOMPARE(cancelled.size(), 0);
    QCOMPARE(unsaved.size(), 0);

    QVERIFY(manager.showDownloadDialog(second));
    auto *dialog = QApplication::activeModalWidget();
    QVERIFY(dialog);
    QVERIFY(dialog->close());
    QCOMPARE(cancelled.size(), 1);
    QCOMPARE(cancelled.takeFirst().at(0).toULongLong(), second.id);
    QCOMPARE(unsaved.size(), 0);
    QCOMPARE(confirmed.size(), 0);

    QVERIFY(manager.showUnsavedChanges(first));
    clickModalButton(QStringLiteral("ui.dialog.cancel"));
    QCOMPARE(unsaved.size(), 1);
    const auto choice = unsaved.takeFirst();
    QCOMPARE(choice.at(0).toULongLong(), first.id);
    QCOMPARE(choice.at(1).value<UI::UnsavedChangesChoice>(), UI::UnsavedChangesChoice::Cancel);
    QCOMPARE(cancelled.size(), 0);
    QCOMPARE(confirmed.size(), 0);
}

void MainWindowTests::approvedCloseBlocksDialogs() {
    UI::UIManager manager;
    manager.showEditorPage();
    QSignalSpy closed(&manager, &UI::UIManager::editorWindowClosed);
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")};

    manager.approveApplicationClose();
    verifyDialogsBlocked(manager, document);
    QTRY_COMPARE(closed.size(), 1);
    verifyDialogsBlocked(manager, document);
}

void MainWindowTests::consoleSubmitsToCurrentDocument() {
    UI::UIManager manager;
    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    manager.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("A")});
    manager.setEditorPanelVisible(UI::EditorPanel::Console, true);
    auto *input = consoleInput();
    QVERIFY(input);
    QSignalSpy requests(&manager, &UI::UIManager::consoleCommandRequested);
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(requests.size(), 0);

    QTest::keyClicks(input, "move 10 20");
    QKeyEvent repeated(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier, {}, true);
    QApplication::sendEvent(input, &repeated);
    QCOMPARE(requests.size(), 0);
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests.first().first().toULongLong(), TEST_DOCUMENT_ID);
    QCOMPARE(requests.takeFirst().last().toString(), QStringLiteral("move 10 20"));

    QTest::keyClicks(input, "  line 2  ");
    manager.showDocument({OTHER_DOCUMENT_ID, {}, QStringLiteral("B")});
    QTest::keyClick(input, Qt::Key_Enter);
    QCOMPARE(requests.size(), 1);
    QCOMPARE(requests.first().first().toULongLong(), OTHER_DOCUMENT_ID);
    QCOMPARE(requests.first().last().toString(), QStringLiteral("  line 2  "));
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(requests.size(), 1);
    QTest::keyClicks(input, "   ");
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(requests.size(), 1);
}

void MainWindowTests::consolePreservesUnavailableInput() {
    UI::UIManager manager;
    manager.showEditorPage();
    manager.setEditorPanelVisible(UI::EditorPanel::Console, true);
    auto *input = consoleInput();
    QVERIFY(input);
    QTest::keyClicks(input, "test");
    const auto draft = input->toPlainText();
    {
        QSignalSpy requests(&manager, &UI::UIManager::consoleCommandRequested);
        QTest::keyClick(input, Qt::Key_Return);
        QCOMPARE(requests.size(), 0);
        QCOMPARE(input->toPlainText(), draft);
    }
    manager.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("A")});
    const auto pending = input->toPlainText();
    QTest::keyClick(input, Qt::Key_Enter);
    QCOMPARE(input->toPlainText(), pending);
    QSignalSpy connected(&manager, &UI::UIManager::consoleCommandRequested);
    QTest::keyClick(input, Qt::Key_Return);
    QCOMPARE(connected.size(), 1);
    QCOMPARE(connected.first().last().toString(), QStringLiteral("test"));
}

void MainWindowTests::notificationFollowsOwnerScreen() {
    const auto screens = QGuiApplication::screens();
    constexpr qsizetype SCREEN_COUNT = 2;
    if (screens.size() < SCREEN_COUNT) {
        QSKIP("This test needs the two displays in NotificationScreens.json.");
    }
    auto *first = screens.first();
    auto *second = screens.last();
    QVERIFY(first && second);
    constexpr qreal NORMAL_SCALE = 1.0;
    constexpr qreal FRACTIONAL_SCALE = 1.25;
    QCOMPARE(first->devicePixelRatio(), NORMAL_SCALE);
    QCOMPARE(second->devicePixelRatio(), FRACTIONAL_SCALE);
    QTest::failOnWarning(QRegularExpression(QStringLiteral("Unable to set geometry.*ui.notification.toast")));

    UI::MainWindow window;
    window.move(first->availableGeometry().topLeft());
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    window.showNotification(QStringLiteral("Tool selected"), UI::NotificationSeverity::Info);
    QPointer<UI::NotificationToast> toast = window.findChild<UI::NotificationToast *>();
    QVERIFY(toast && toast->isWindow());
    const QSize expectedSize(UI::Metrics::Notifications::NOTIFICATION_WIDTH, UI::Metrics::Notifications::NOTIFICATION_MINIMUM_HEIGHT);
    const QPoint margin(UI::Metrics::Notifications::NOTIFICATION_CORNER_MARGIN, UI::Metrics::Notifications::NOTIFICATION_CORNER_MARGIN);

    // The corner crosses the boundary before most of the editor does.
    const QRect area = first->availableGeometry();
    window.move(area.right() - window.width() + expectedSize.width(), area.bottom() - window.rect().center().y());
    QTRY_COMPARE(window.screen(), first);
    QTRY_VERIFY(first->availableGeometry().contains(toast->geometry()));

    for (QScreen *target : {second, first}) {
        window.move(target->availableGeometry().center() - window.rect().center());
        QTRY_COMPARE(window.screen(), target);
        QTRY_VERIFY(toast && toast->isVisible() && toast->windowHandle());
        QTRY_COMPARE(toast->screen(), target);
        QTRY_COMPARE(toast->windowHandle()->devicePixelRatio(), target->devicePixelRatio());
        QTRY_COMPARE(toast->windowHandle()->size(), expectedSize);
        const QPoint corner = window.mapToGlobal(window.rect().bottomRight()) - margin;
        QTRY_COMPARE(toast->geometry().bottomRight(), corner);
    }
}

#ifdef Q_OS_LINUX
void MainWindowTests::linuxWindowCorners() {
    UI::AppTheme::applyTo(*qApp);
    UI::MainWindow window;
    // Exercise dimensions that end between physical pixels at 125% scale.
    window.resize(window.size() - QSize(1, 1));
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    auto *bar = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::TopBarStart));
    QVERIFY(bar);
    auto *close = bar->findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::CloseWindow));
    QVERIFY(close && close->isVisible());
    close->setNativeHover(true);

    const auto checkCorners = [&window](bool rounded, const QColor &background) {
        const QImage frame = window.grab().toImage();
        QVERIFY(!frame.isNull());
        const QRect bounds = frame.rect();
        for (const QPoint &corner : {bounds.topLeft(), bounds.topRight(), bounds.bottomLeft(), bounds.bottomRight()}) {
            QCOMPARE(frame.pixelColor(corner).alpha(), rounded ? 0 : 255);
        }
        if (!rounded) {
            QCOMPARE(frame.pixelColor(bounds.topRight()), background);
            return;
        }
        const int radius = qRound(UI::Metrics::Window::WINDOW_CORNER_RADIUS * frame.devicePixelRatio());
        QCOMPARE(frame.pixelColor(bounds.right() - radius, 0), background);
        bool smoothEdge = false;
        for (int x = 0; x < radius; ++x) {
            const int alpha = frame.pixelColor(bounds.right() - x, 0).alpha();
            if (alpha > 0 && alpha < 255) {
                smoothEdge = true;
                break;
            }
        }
        QVERIFY(smoothEdge);
    };

    const auto &colors = UI::AppTheme::currentPalette();
    checkCorners(true, colors.danger);
    close->setDown(true);
    checkCorners(true, colors.dangerPressed);
    close->setDown(false);
    window.showMaximized();
    checkCorners(false, colors.danger);
    window.showFullScreen();
    checkCorners(false, colors.danger);
    window.showNormal();
    checkCorners(true, colors.danger);
}

void MainWindowTests::linuxOverflowPanelCorners() {
    UI::AppTheme::applyTo(*qApp);
    UI::ToolOverflowPanel overflowPanel(UI::Metrics::Geometry::THIRTY_TWO_PIXELS);
    overflowPanel.setViewportWidth(UI::Metrics::Geometry::THIRTY_TWO_PIXELS);
    overflowPanel.show();
    QVERIFY(QTest::qWaitForWindowExposed(&overflowPanel));
    const QImage overflowFrame = overflowPanel.grab().toImage();
    QVERIFY(!overflowFrame.isNull());
    QCOMPARE(overflowFrame.pixelColor(QPoint()).alpha(), 0);
    bool smoothOverflowCorner = false;
    const qint32 menuRadius = qRound(UI::Metrics::Menus::MENU_RADIUS * overflowFrame.devicePixelRatio());
    for (qint32 x = 0; x <= menuRadius; ++x) {
        const auto alpha = overflowFrame.pixelColor(x, 0).alpha();
        if (alpha > 0 && alpha < 255) {
            smoothOverflowCorner = true;
            break;
        }
    }
    QVERIFY(smoothOverflowCorner);
    overflowPanel.hide();

    QWidget root;
    root.resize(UI::Metrics::Window::APPLICATION_WINDOW_MINIMUM_WIDTH, UI::Metrics::Window::APPLICATION_WINDOW_MINIMUM_HEIGHT);
    UI::ResponsiveToolStrip strip(UI::Metrics::Geometry::THIRTY_TWO_PIXELS, UI::Metrics::Geometry::THIRTY_TWO_PIXELS, &root);
    strip.setGeometry(0, 0, UI::Metrics::Geometry::THIRTY_TWO_PIXELS, UI::Metrics::Geometry::THIRTY_TWO_PIXELS);
    for (qint32 index = 0; index < 3; ++index) {
        strip.addItem(new QPushButton(QString::number(index), &root));
    }
    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    auto *overflowButton = root.findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::OverflowButtons));
    QVERIFY(overflowButton);
    QTRY_VERIFY(!overflowButton->isHidden());
    QTest::mouseClick(overflowButton, Qt::LeftButton);
    auto *openedPanel = root.findChild<UI::ToolOverflowPanel *>(UI::objectNameFor(UI::WidgetName::ResponsiveToolStripOverflowPanel));
    QVERIFY(openedPanel);
    QTRY_VERIFY(openedPanel->isVisible());
    QTRY_VERIFY(openedPanel->windowHandle() && openedPanel->windowHandle()->isExposed());
    const QPoint expected = overflowButton->mapToGlobal(QPoint(0, overflowButton->height()));
    QTRY_COMPARE(openedPanel->geometry().topLeft(), expected);
}

void MainWindowTests::linuxEditorWindow() {
    const QString platform = QGuiApplication::platformName();
    const bool wayland = platform.startsWith(QStringLiteral("wayland"));
    if (!wayland && platform != QStringLiteral("xcb")) {
        QSKIP("Requires Wayland or X11 and an OpenGL context.");
    }
    QTest::failOnWarning(QRegularExpression(QStringLiteral("setting window opacity|Unable to set geometry")));
    UI::AppTheme::applyTo(*qApp);
    QSize presented;
    UI::MainWindow window;
    auto *surface = new TestRenderWindow;
    connect(surface, &QOpenGLWindow::frameSwapped, &window, [surface, &presented]() { presented = surface->size(); });
    window.setMainEditorWindowRender(surface);
    window.showStartPage();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    const QSize initial = window.size();
    window.showDocument({TEST_DOCUMENT_ID, QStringLiteral("test.ourpaint"), QStringLiteral("Test drawing")});
    QTRY_VERIFY(presented.isValid() && window.isNotificationPresentationReady());
    QCOMPARE(window.size(), initial);
    QVERIFY(window.centralWidget());
    QVERIFY(window.centralWidget()->mask().isEmpty());
    const QImage frame = window.grab().toImage();
    QVERIFY(!frame.isNull());
    QCOMPARE(frame.pixelColor(QPoint()).alpha(), 0);
    const qint32 radius = qRound(UI::Metrics::Window::WINDOW_CORNER_RADIUS * frame.devicePixelRatio());
    QVERIFY(radius < frame.width());
    bool smoothEdge = false;
    for (qint32 x = 0; x < radius; ++x) {
        const auto alpha = frame.pixelColor(x, 0).alphaF();
        if (alpha > 0.0 && alpha < 1.0) {
            smoothEdge = true;
            break;
        }
    }
    QVERIFY(smoothEdge);

    auto *editor = window.findChild<UI::EditorPage *>();
    QVERIFY(editor);
    auto *close = editor->findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::CloseWindow));
    QVERIFY(close);
    close->setNativeHover(true);
    const QImage hovered = window.grab().toImage();
    QCOMPARE(hovered.size(), frame.size());
    const int right = frame.rect().right();
    QCOMPARE(hovered.pixelColor(right - radius, 0), UI::AppTheme::currentPalette().danger);
    for (int x = right - radius; x <= right; ++x) {
        QCOMPARE(hovered.pixelColor(x, 0).alpha(), frame.pixelColor(x, 0).alpha());
    }
    close->setNativeHover(false);

    const QPoint center = window.rect().center();
    constexpr qint32 EDGE = UI::Metrics::Geometry::ONE_PIXEL;
    auto *handle = window.windowHandle();
    QVERIFY(handle);
    // Inspect each move before native enter/leave events can change the cursor again.
    const auto hover = [handle](const QPoint &point) {
        QMouseEvent move(QEvent::MouseMove, point, handle->mapToGlobal(point), Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(handle, &move);
    };
    hover(QPoint(EDGE, center.y()));
    QCOMPARE(window.cursor().shape(), Qt::SizeHorCursor);
    hover(QPoint(center.x(), EDGE));
    QCOMPARE(window.cursor().shape(), Qt::SizeVerCursor);
    hover(QPoint(EDGE, EDGE));
    QCOMPARE(window.cursor().shape(), Qt::SizeFDiagCursor);
    hover(QPoint(window.rect().right() - EDGE, EDGE));
    QCOMPARE(window.cursor().shape(), Qt::SizeBDiagCursor);
    hover(center);
    QCOMPARE(window.cursor().shape(), Qt::ArrowCursor);

    auto *actions = window.findChild<UI::ActionSystem *>();
    QVERIFY(actions);
    auto *open = actions->action(UI::ActionId::OpenDocumentFile);
    QVERIFY(open);
    // Inspect the shortcut without opening a native file chooser.
    disconnect(open, &QAction::triggered, actions, nullptr);
    surface->requestActivate();
    if (!wayland) {
        QTRY_COMPARE(QGuiApplication::focusWindow(), surface);
    }
    const auto checkShortcut = [&](const UI::ActionId id, const Qt::Key key, const char16_t russian) {
        auto *action = actions->action(id);
        QVERIFY(action);
        QSignalSpy triggered(action, &QAction::triggered);
        QTest::keyClick(surface, key, Qt::ControlModifier);
        QCOMPARE(triggered.size(), 1);
        QTest::sendKeyEvent(QTest::Click, surface, static_cast<Qt::Key>(russian), '\0', Qt::ControlModifier);
        QCOMPARE(triggered.size(), 2);
    };
    checkShortcut(UI::ActionId::CreateDocument, Qt::Key_N, u'\u0422');
    checkShortcut(UI::ActionId::OpenDocumentFile, Qt::Key_O, u'\u0429');
    checkShortcut(UI::ActionId::SaveDocument, Qt::Key_S, u'\u042B');

    auto *tabs = window.findChild<UI::TabPanelWidget *>();
    QVERIFY(tabs && tabs->activeTab());
    auto *tab = tabs->activeTab();
    const QPoint dock = tab->mapToGlobal(tab->rect().center());
    const QPoint outside = window.mapToGlobal(center);
    QVERIFY(!QGuiApplication::overrideCursor());
    tab->dragMoved(tab, outside, true);
    auto *preview = tabs->findChild<UI::DocumentTabWidget *>(UI::objectNameFor(UI::WidgetName::FloatingDocumentTabPreview));
    QVERIFY(preview);
    if (wayland) {
        QVERIFY(!preview->isWindow());
        const auto *cursor = QGuiApplication::overrideCursor();
        QVERIFY(cursor && !cursor->pixmap().isNull());
        QCOMPARE(cursor->pixmap().deviceIndependentSize().toSize(), tab->size());
    } else {
        QTRY_VERIFY((preview->geometry().center() - outside).manhattanLength() <= UI::Metrics::Geometry::TWO_PIXELS);
    }
    tab->dragFinished(tab, dock, true);
    QVERIFY(!QGuiApplication::overrideCursor());
    QVERIFY(tab->isVisible());
    QCOMPARE(tabs->activeTab(), tab);

    window.showNotification(QStringLiteral("Tool selected"), UI::NotificationSeverity::Info);
    QPointer<UI::NotificationToast> toast = window.findChild<UI::NotificationToast *>();
    QVERIFY(toast);
    if (wayland) {
        QCOMPARE(toast->windowType(), Qt::ToolTip);
    }
    auto *container = window.findChild<QWidget *>(QStringLiteral("ui.workspace.renderContainer"));
    QVERIFY(container);
    const QSize initialSurface = container->size();
    const QPoint margin(UI::Metrics::Notifications::NOTIFICATION_CORNER_MARGIN, UI::Metrics::Notifications::NOTIFICATION_CORNER_MARGIN);
    const QSize delta(UI::Metrics::Geometry::EIGHTY_PIXELS, UI::Metrics::Geometry::FORTY_PIXELS);
    for (const QSize &requested : {initial + delta, initial - delta, initial}) {
        presented = {};
        window.resize(requested);
        QTRY_COMPARE(window.size(), requested);
        QTRY_VERIFY(window.updatesEnabled() && presented == container->size());
        QCOMPARE(surface->size(), container->size());
        QTRY_VERIFY(toast && toast->windowHandle() && toast->windowHandle()->isExposed());
        QCOMPARE(toast->windowHandle()->transientParent(), handle);
        QTRY_COMPARE(toast->geometry().bottomRight(), window.mapToGlobal(window.rect().bottomRight()) - margin);
    }
    window.hideNotification();
    if (!wayland && QGuiApplication::screens().size() > 1) {
        const auto *home = window.screen();
        for (auto *screen : QGuiApplication::screens()) {
            window.move(screen->availableGeometry().center() - window.rect().center());
            QTRY_COMPARE(window.screen(), screen);
            QCOMPARE(window.size(), initial);
        }
        window.move(home->availableGeometry().center() - window.rect().center());
        QTRY_COMPARE(window.screen(), home);
        QCOMPARE(window.size(), initial);
    }
    // Keep resizing until the live surface presents a frame at a different size.
    presented = {};
    QTimer drag;
    constexpr qint32 DRAG_INTERVAL_MS = 16;
    bool growing = true;
    connect(&drag, &QTimer::timeout, &window, [&]() {
        window.resize(growing ? initial + delta : initial - delta);
        growing = !growing;
    });
    drag.start(DRAG_INTERVAL_MS);
    QTRY_VERIFY(presented.isValid() && presented != initialSurface);
    drag.stop();
    QVERIFY(container->isVisible() && surface->isExposed());
    QVERIFY(window.updatesEnabled());
    presented = {};
    window.resize(initial);
    QTRY_VERIFY(container->isVisible() && surface->isExposed() && window.size() == initial && container->size() == initialSurface &&
                presented == initialSurface);
    QCOMPARE(surface->size(), initialSurface);
    const QImage rendered = surface->grabFramebuffer();
    QVERIFY(!rendered.isNull());
    QCOMPARE(rendered.pixelColor(rendered.rect().center()), QColor(Qt::cyan));
    window.clearMainEditorRender();
    QVERIFY(window.updatesEnabled());

    connect(&window, &UI::MainWindow::closeRequested, &window, &UI::MainWindow::approveClose);
    window.close();
    QTRY_VERIFY(!window.isVisible());
}
#endif

void MainWindowTests::tabContextMenuClosesSnapshot_data() {
    using UI::TextId;
    QTest::addColumn<int>("tabCount");
    QTest::addColumn<int>("contextIndex");
    QTest::addColumn<TextId>("selectedAction");
    QTest::addColumn<QList<UI::DocumentID>>("expectedClosed");
    constexpr int TAB_COUNT = 5;
    constexpr int CENTER_TAB = 2;
    QTest::newRow("close left") << TAB_COUNT << CENTER_TAB << TextId::TabCloseLeft << QList<UI::DocumentID>{1, 2};
    QTest::newRow("close right") << TAB_COUNT << CENTER_TAB << TextId::TabCloseRight << QList<UI::DocumentID>{4, 5};
    QTest::newRow("close others") << TAB_COUNT << CENTER_TAB << TextId::TabCloseOthers << QList<UI::DocumentID>{1, 2, 4, 5};
    QTest::newRow("close all") << TAB_COUNT << CENTER_TAB << TextId::TabCloseAll << QList<UI::DocumentID>{1, 2, 3, 4, 5};
    QTest::newRow("first tab") << 3 << 0 << TextId::TabCloseRight << QList<UI::DocumentID>{2, 3};
    QTest::newRow("last tab") << 3 << 2 << TextId::TabCloseLeft << QList<UI::DocumentID>{1, 2};
    QTest::newRow("single tab") << 1 << 0 << TextId::TabClose << QList<UI::DocumentID>{1};
}

void MainWindowTests::tabContextMenuClosesSnapshot() {
    using UI::TextId;
    QFETCH(int, tabCount);
    QFETCH(int, contextIndex);
    QFETCH(TextId, selectedAction);
    QFETCH(QList<UI::DocumentID>, expectedClosed);

    UI::UIManager manager;
    for (int index = 0; index < tabCount; ++index) {
        manager.showDocument({static_cast<UI::DocumentID>(index + 1), {}, QString::number(index + 1)});
    }
    auto *window = topLevelWindow<UI::MainWindow>();
    QVERIFY(window);
    auto *tabs = window->findChild<UI::TabPanelWidget *>();
    QVERIFY(tabs && tabs->activeTab());
    auto *originalActiveTab = tabs->activeTab();
    const auto contextId = static_cast<UI::DocumentID>(contextIndex + 1);
    const auto documentTabs = tabs->findChildren<UI::DocumentTabWidget *>();
    const auto context =
        std::find_if(documentTabs.begin(), documentTabs.end(), [contextId](const UI::DocumentTabWidget *tab) { return tab->document().id == contextId; });
    QVERIFY(context != documentTabs.end());
    auto *contextTab = *context;
    const QPoint localPosition = contextTab->rect().center();
    QContextMenuEvent openEvent(QContextMenuEvent::Mouse, localPosition, contextTab->mapToGlobal(localPosition));
    QApplication::sendEvent(contextTab, &openEvent);
    QPointer<QMenu> menu = tabs->findChild<QMenu *>(UI::objectNameFor(UI::WidgetName::TabContextMenu));
    QVERIFY(menu && menu->isVisible());
    QCOMPARE(tabs->activeTab(), originalActiveTab);

    const QList<std::optional<TextId>> expectedLayout{TextId::TabRename,   std::nullopt,           TextId::TabDelete,    TextId::TabClose,
                                                      std::nullopt,        TextId::TabCloseOthers, TextId::TabCloseLeft, TextId::TabCloseRight,
                                                      TextId::TabCloseAll, std::nullopt,           TextId::TabDetach};
    const auto actions = menu->actions();
    QCOMPARE(actions.size(), expectedLayout.size());
    QAction *actionToTrigger = nullptr;
    for (qsizetype index = 0; index < actions.size(); ++index) {
        auto *action = actions.at(index);
        const auto textId = expectedLayout.at(index);
        QCOMPARE(action->isSeparator(), !textId.has_value());
        if (!textId) {
            continue;
        }
        QCOMPARE(action->text(), UI::TranslationManager::translatedText(*textId));
        const bool enabled = (*textId != TextId::TabCloseOthers || tabCount > 1) && (*textId != TextId::TabCloseLeft || contextIndex > 0) &&
                             (*textId != TextId::TabCloseRight || contextIndex < tabCount - 1);
        QCOMPARE(action->isEnabled(), enabled);
        if (textId == selectedAction) {
            actionToTrigger = action;
        }
    }
    QVERIFY(actionToTrigger && actionToTrigger->isEnabled());
    QList<UI::DocumentID> closed;
    connect(&manager, &UI::UIManager::actionRequested, &manager, [&](const UI::ActionRequest &request) {
        QCOMPARE(request.id, UI::ActionId::CloseDocument);
        const auto *id = std::get_if<UI::DocumentID>(&request.payload);
        QVERIFY(id);
        if (closed.isEmpty()) {
            QCOMPARE(tabs->activeTab(), contextTab);
        }
        closed.append(*id);
        manager.closeDocumentTab(*id);
    });

    menu->setActiveAction(actionToTrigger);
    QTest::keyClick(menu.data(), Qt::Key_Return);
    QCOMPARE(closed, expectedClosed);
    QTRY_VERIFY(!menu || !menu->isVisible());
    if (expectedClosed.contains(contextId)) {
        QVERIFY(!tabs->activeTab());
    } else {
        QCOMPARE(tabs->activeTab(), contextTab);
    }
}

namespace {
void requestDetachFromMenu(UI::TabPanelWidget *tabs, UI::DocumentTabWidget *tab) {
    tab->contextMenuRequested(tab, tab->mapToGlobal(tab->rect().center()));
    auto *menu = tabs->findChild<QMenu *>(UI::objectNameFor(UI::WidgetName::TabContextMenu));
    QVERIFY(menu);
    auto *detach = menu->findChild<QAction *>(UI::actionObjectName(UI::ActionId::DetachDocument));
    QVERIFY(detach);
    detach->trigger();
    menu->close();
}
}  // namespace

void MainWindowTests::detachWaitsForConfirmation_data() {
    QTest::addColumn<bool>("drag");
    QTest::newRow("context menu") << false;
    QTest::newRow("drag outside") << true;
}

void MainWindowTests::detachWaitsForConfirmation() {
    QFETCH(bool, drag);
    UI::MainWindow window;
    window.showDocument({TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")});
    auto *tabs = window.findChild<UI::TabPanelWidget *>();
    QVERIFY(tabs && tabs->activeTab());
    auto *tab = tabs->activeTab();
    QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
    QSignalSpy changes(&window, &UI::MainWindow::activeDocumentChanged);
    QSignalSpy startPage(&window, &UI::MainWindow::startPageShown);
    if (drag) {
        const auto outside = window.mapToGlobal(window.rect().center());
        tab->dragMoved(tab, outside, true);
        tab->dragFinished(tab, outside, true);
    } else {
        requestDetachFromMenu(tabs, tab);
    }
    QCOMPARE(requests.size(), 1);
    const auto request = requests.first().first().value<UI::ActionRequest>();
    QCOMPARE(request.id, UI::ActionId::DetachDocument);
    const auto *id = std::get_if<UI::DocumentID>(&request.payload);
    QVERIFY(id && *id == TEST_DOCUMENT_ID);
    QCOMPARE(tabs->activeTab(), tab);
    QVERIFY(tab->isVisible());
    QCOMPARE(changes.size(), 0);
    QCOMPARE(startPage.size(), 0);
    QVERIFY(!tabs->findChild<UI::DocumentTabWidget *>(UI::objectNameFor(UI::WidgetName::FloatingDocumentTabPreview)));

    // The host confirms only once the destination is ready.
    window.closeDocumentTab(*id);
    QVERIFY(!tabs->activeTab());
    QCOMPARE(changes.size(), 1);
    QCOMPARE(changes.first().first().toULongLong(), 0);
    QCOMPARE(startPage.size(), 1);
    QCOMPARE(requests.size(), 1);
}

void MainWindowTests::rejectedDetachPreservesTabOrder() {
    UI::TabPanelWidget tabs;
    constexpr UI::DocumentID OTHER_DOCUMENT_ID = 2;
    auto *first = tabs.addDocumentTab({TEST_DOCUMENT_ID, {}, QStringLiteral("First")});
    auto *second = tabs.addDocumentTab({OTHER_DOCUMENT_ID, {}, QStringLiteral("Second")});
    QVERIFY(first && second);
    tabs.show();
    QTRY_VERIFY(first->isVisible() && first->x() < second->x());
    QSignalSpy changes(&tabs, &UI::TabPanelWidget::activeTabChanged);
    requestDetachFromMenu(&tabs, first);
    QCOMPARE(tabs.activeTab(), second);
    QVERIFY(first->isVisible());

    const auto outside = tabs.mapToGlobal(QPoint(tabs.width(), tabs.height()));
    const auto left = tabs.mapToGlobal(QPoint(0, tabs.rect().center().y()));
    second->dragMoved(second, outside, true);
    second->dragMoved(second, left, true);
    second->dragFinished(second, outside, true);
    QCOMPARE(changes.size(), 0);
    QCOMPARE(tabs.activeTab(), second);
    QTRY_VERIFY(first->isVisible() && second->isVisible() && first->x() < second->x());
}

void MainWindowTests::hostCanConfirmDetachImmediately() {
    UI::UIManager manager;
    const UI::DocumentInfo document{TEST_DOCUMENT_ID, {}, QStringLiteral("Drawing")};
    manager.showDocument(document);
    UI::TabPanelWidget *tabs = nullptr;
    const auto windows = QApplication::topLevelWidgets();
    for (auto *window : windows) {
        if (qobject_cast<UI::MainWindow *>(window)) {
            tabs = window->findChild<UI::TabPanelWidget *>();
            break;
        }
    }
    QVERIFY(tabs && tabs->activeTab());
    QPointer<QWindow> destination;
    QSignalSpy empty(tabs, &UI::TabPanelWidget::documentTabsEmpty);
    connect(&manager, &UI::UIManager::actionRequested, &manager, [&](const UI::ActionRequest &request) {
        const auto *id = std::get_if<UI::DocumentID>(&request.payload);
        if (request.id != UI::ActionId::DetachDocument || !id || *id != document.id) {
            return;
        }
        QVERIFY(tabs->activeTab() && tabs->activeTab()->isVisible());
        destination = new QWindow;
        manager.createAndShowLightEditorWindowWithRenderWindow(document, destination.data());
        QVERIFY(destination && destination->parent());
        manager.closeDocumentTab(*id);
    });
    auto *tab = tabs->activeTab();
    const auto outside = tabs->mapToGlobal(QPoint(tabs->width(), tabs->height()));
    tab->dragMoved(tab, outside, true);
    tab->dragFinished(tab, outside, true);
    QCOMPARE(empty.size(), 1);
    QVERIFY(!tabs->activeTab());
    QVERIFY(destination);
    manager.closeLightEditorWindow(document.id);
    QTRY_VERIFY(destination.isNull());
}

QTEST_MAIN(MainWindowTests)

#include "MainWindowTests.moc"
