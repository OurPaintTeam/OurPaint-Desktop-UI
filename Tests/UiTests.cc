#include <Actions/ActionCatalog.h>
#include <Actions/ActionSystem.h>
#include <Resources/ResourceInitializer.h>
#include <Widgets/ToolOverflowPanel.h>
#ifndef OURPAINT_WASM
#include <Widgets/Start/DocumentFileWidget.h>
#include <Widgets/Start/DocumentLoaderWidget.h>
#endif
#include <Widgets/NotificationManager.h>
#include <Widgets/NotificationToast.h>
#include <Render/RenderHostWidget.h>
#include <Widgets/Panels/ParameterInputPanel.h>
#include <Appearance/AppStyle.h>
#include <Appearance/Metrics.h>
#include <Application/UIManager.h>
#include <Controls/ToolButton.h>
#include <Controls/WidgetName.h>
#include <Controls/ToolMenuButton.h>
#ifdef OURPAINT_WASM
#include <Diagnostics/ApplicationLogger.h>
#endif
#include <Menus/BaseToolsMenu.h>
#include <Widgets/Editor/ToolsWidget.h>
#include <Widgets/Editor/ToolNavigationWidget.h>
#include <Widgets/Editor/TabPanelWidget.h>
#include <Widgets/Editor/DocumentTabWidget.h>
#include <Widgets/Editor/RenameTabLineEdit.h>
#include <Widgets/ResponsiveToolStrip.h>
#include <Widgets/Panels/SettingsPanel.h>
#include <Pages/EditorPage.h>
#include <Localization/TranslationManager.h>
#include <Windows/Chrome/EditorTopBar.h>
#ifndef OURPAINT_WASM
#include <Windows/LightEditorWindow.h>
#endif
#include <Windows/MainWindow.h>

#include <QApplication>
#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDragEnterEvent>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMimeData>
#include <QMenu>
#include <QPushButton>
#include <QPainter>
#include <QSignalSpy>
#include <QSlider>
#include <QStyleOptionSlider>
#include <QSize>
#include <QStackedWidget>
#include <QTemporaryDir>
#include <QToolButton>
#include <QTimer>
#include <QTranslator>
#include <QWindow>
#include <QtTest>

#include <algorithm>

namespace {
#ifndef OURPAINT_WASM
    UI::LightEditorWindow *activeLightEditor() {
        const auto windows = QApplication::topLevelWidgets();
        for (auto *widget : windows) {
            auto *editor = qobject_cast<UI::LightEditorWindow *>(widget);
            if (editor && editor->isVisible()) {
                return editor;
            }
        }
        return nullptr;
    }
#endif

    QList<QWidget *> visibleStripItems(QWidget *strip) {
        QList<QWidget *> items;
        for (QWidget *child : strip->findChildren<QWidget *>(QString(), Qt::FindDirectChildrenOnly)) {
            if (child->parentWidget() == strip && child->isVisible() && !child->isWindow()) {
                items.append(child);
            }
        }
        std::sort(items.begin(), items.end(), [](const QWidget *left, const QWidget *right) {
            return left->geometry().left() < right->geometry().left();
        });
        return items;
    }

    bool stripItemsKeepFixedSpacing(QWidget *strip, const int spacing) {
        const QList<QWidget *> items = visibleStripItems(strip);
        for (qsizetype index = 0; index < items.size(); ++index) {
            const QRect geometry = items.at(index)->geometry();
            if (geometry.width() <= 0 || geometry.height() <= 0 || geometry.left() < 0 ||
                geometry.right() >= strip->width()) {
                return false;
            }
            if (index > 0 && geometry.left() != items.at(index - 1)->geometry().right() + spacing + 1) {
                return false;
            }
        }
        return true;
    }
}

class UiTests final : public QObject {
    Q_OBJECT

private slots:
#ifdef OURPAINT_WASM
    void webLoggerUsesQtMessagesWithoutInstallingAFileLogger() {
        QObject widget;
        widget.setObjectName(QStringLiteral("test.widget"));
        const UI::LogContextScope scope(UI::LogCategory::Documents, &widget);
        QTest::ignoreMessage(QtWarningMsg, "[WARNING] [documents] [test.widget] Browser log");
        UI::ApplicationLogger::write(UI::LogLevel::Warning, UI::LogCategory::General,
                                     nullptr, QStringLiteral("Browser log"));
    }
#endif

    void platformSpecificAssetsAndActions() {
        UI::initializeResources();
#ifdef OURPAINT_WASM
        constexpr bool isWeb = true;
#else
        constexpr bool isWeb = false;
#endif
        const auto hasIcon = [](const char *name) {
            return QFile::exists(QStringLiteral(":/OurPaint/Icons/") + QString::fromLatin1(name));
        };
        QVERIFY(hasIcon("WindowControls/Close.svg"));  // Settings and other panels still close.
        QVERIFY(hasIcon("FileMenu/FileOpen.svg"));
        QCOMPARE(hasIcon("FileMenu/Download.svg"), isWeb);
        QCOMPARE(hasIcon("FileMenu/DownloadAll.svg"), isWeb);
        QCOMPARE(hasIcon("FileMenu/Save.svg"), !isWeb);
        QCOMPARE(hasIcon("FileMenu/SaveAll.svg"), !isWeb);
        QVERIFY(hasIcon("FileMenu/Script.svg"));
        QCOMPARE(hasIcon("LightEditor/Home.svg"), !isWeb);
        QCOMPARE(hasIcon("WindowControls/Minimize.svg"), !isWeb);
        QCOMPARE(hasIcon("WindowControls/Maximize.svg"), !isWeb);
        QCOMPARE(hasIcon("WindowControls/Restore.svg"), !isWeb);
        QCOMPARE(hasIcon("StartPage/CreateDocument.svg"), !isWeb);
        QCOMPARE(hasIcon("StartPage/OpenDirectory.svg"), !isWeb);
        QCOMPARE(hasIcon("StartPage/EditDocument.svg"), !isWeb);
        QCOMPARE(hasIcon("StartPage/DeleteDocument.svg"), !isWeb);

        const auto hasAction = [](const char *name) {
            const auto definitions = UI::actionDefinitions();
            return std::any_of(definitions.begin(), definitions.end(), [name](const auto& action) {
                return QByteArray(action.objectName) == name;
            });
        };
        QVERIFY(hasAction("ui.action.script.open"));
        QCOMPARE(hasAction("ui.action.document.detach"), !isWeb);
        QCOMPARE(hasAction("ui.action.document.delete"), !isWeb);
        QCOMPARE(hasAction("ui.action.document.save"), !isWeb);
        QCOMPARE(hasAction("ui.action.document.download"), isWeb);

        for (const auto *language : {"ru", "be"}) {
            QTranslator catalog;
            QVERIFY(catalog.load(QStringLiteral(":/OurPaint/Translations/OurPaint_%1.qm")
                                     .arg(QString::fromLatin1(language))));
            QVERIFY(!catalog.translate("UI", "Close").isEmpty());
            QVERIFY(!catalog.translate("UI", "Open script").isEmpty());
            QVERIFY(!catalog.translate("UI", "Text scripts (*.txt)").isEmpty());
            QCOMPARE(!catalog.translate("UI", "Save all").isEmpty(), !isWeb);
            QCOMPARE(!catalog.translate("UI", "Download all").isEmpty(), isWeb);
            QCOMPARE(!catalog.translate("UI", "OurPaint Light Editor").isEmpty(), !isWeb);
        }
    }

    void renderHostOwnsAndReplacesRenderWindows() {
        UI::RenderHostWidget renderHost;
        QPointer<QWindow> first = new QWindow;
        renderHost.setQWindowRender(first);
        renderHost.setQWindowRender(first);
        renderHost.setQWindowRender(nullptr);
        QVERIFY(first);

        QPointer<QWindow> second = new QWindow;
        renderHost.setQWindowRender(second);
        QVERIFY(first.isNull());
        QVERIFY(second);

        QPointer<QWindow> replacement = new QWindow;
        renderHost.setQWindowRender(replacement);
        QVERIFY(second.isNull());
        renderHost.clearRender();
        QVERIFY(replacement.isNull());
        renderHost.clearRender();
    }

    void managerForwardsAndOwnsRenderWindows() {
        UI::UIManager manager;
        QPointer<QWindow> mainRender = new QWindow;
        manager.setMainEditorWindowRender(mainRender);
        manager.clearMainEditorRender();
        QVERIFY(mainRender.isNull());

#ifndef OURPAINT_WASM
        QPointer<QWindow> lightRender = new QWindow;
        const UI::DocumentInfo document{1, {}, QStringLiteral("Native window")};
        manager.createAndShowLightEditorWindowWithRenderWindow(document, lightRender);
        manager.createAndShowLightEditorWindowWithRenderWindow(document, lightRender);
        QVERIFY(lightRender);
        manager.closeLightEditorWindow(document.id);
        QTRY_VERIFY(lightRender.isNull());
#endif
    }

    void catalogNamesAreUniqueAcrossActionsAndTools() {
        QSet<QString> names;
        const auto verifyName = [&names](const QString& name) {
            QVERIFY(!name.isEmpty());
            QVERIFY2(!names.contains(name), qPrintable(name));
            names.insert(name);
        };
        for (const auto& entry : UI::actionDefinitions()) {
            verifyName(UI::actionObjectName(entry.id));
        }
        for (const auto type : UI::PRIMITIVE_TYPES) {
            verifyName(UI::objectNameFor(type));
        }
        for (const auto type : UI::SKETCH_TOOL_TYPES) {
            verifyName(UI::objectNameFor(type));
        }
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            verifyName(UI::objectNameFor(type));
        }
    }

    void windowActionsUseCatalogNamesAndText() {
        QWidget scope;
        UI::ActionSystem actions(&scope);
        for (const auto& entry : UI::actionDefinitions()) {
            if (const auto *action = actions.action(entry.id)) {
                QCOMPARE(action->objectName(), UI::actionObjectName(entry.id));
                QVERIFY(!action->text().isEmpty());
            }
        }
        QVERIFY(actions.action(UI::ActionId::Undo));
    }

    void catalogActionIconRenders_data() {
        QTest::addColumn<QString>("resource");
        for (const auto& entry : UI::actionDefinitions()) {
            if (entry.buttonName) {
                QTest::newRow(qPrintable(UI::actionObjectName(entry.id)))
                    << UI::buttonIconResourcePath(*entry.buttonName);
            }
        }
    }

    void catalogActionIconRenders() {
        QFETCH(QString, resource);
        UI::initializeResources();
        QVERIFY2(!QIcon(resource).pixmap(20, 20).isNull(), qPrintable(resource));
    }

    void sketchToolIconRenders_data() {
        QTest::addColumn<QString>("resource");
        const auto add = [](const auto type) {
            QTest::newRow(qPrintable(UI::objectNameFor(type))) << UI::iconResourcePath(type);
        };
        for (const auto type : UI::PRIMITIVE_TYPES) {
            add(type);
        }
        for (const auto type : UI::SKETCH_TOOL_TYPES) {
            add(type);
        }
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            add(type);
        }
    }

    void sketchToolIconRenders() {
        QFETCH(QString, resource);
        UI::initializeResources();
        QVERIFY2(!QIcon(resource).pixmap(24, 24).isNull(), qPrintable(resource));
    }

    void sketchToolLabelsAreNotEmpty() {
        const auto verify = [](const auto type) {
            QVERIFY2(!UI::displayName(type).isEmpty(), qPrintable(UI::objectNameFor(type)));
        };
        for (const auto type : UI::PRIMITIVE_TYPES) {
            verify(type);
        }
        for (const auto type : UI::SKETCH_TOOL_TYPES) {
            verify(type);
        }
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            verify(type);
        }
    }

    void constraintVideoResourceExists_data() {
        QTest::addColumn<QString>("resource");
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            QTest::newRow(qPrintable(UI::objectNameFor(type))) << UI::videoResourcePath(type);
        }
    }

    void constraintVideoResourceExists() {
        QFETCH(QString, resource);
        UI::initializeResources();
        QVERIFY2(QFile::exists(resource), qPrintable(resource));
    }

    void constraintShortcutsAreUnique() {
        QSet<QString> shortcuts;
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            const auto shortcut = UI::constraintShortcut(type).toString();
            QVERIFY(!shortcut.isEmpty());
            QVERIFY(!shortcuts.contains(shortcut));
            shortcuts.insert(shortcut);
        }
        QCOMPARE(shortcuts.size(), 21);
        QCOMPARE(UI::constraintShortcut(UI::USER_CONSTRAINT_ORDER[0]), QKeySequence(Qt::Key_0));
        QCOMPARE(UI::constraintShortcut(UI::USER_CONSTRAINT_ORDER[10]), QKeySequence(Qt::SHIFT | Qt::Key_0));
        QCOMPARE(UI::constraintShortcut(UI::USER_CONSTRAINT_ORDER[20]), QKeySequence(Qt::CTRL | Qt::Key_0));
    }

    void actionsAndShortcuts() {
        UI::MainWindow window;
        QSignalSpy spy(&window, &UI::MainWindow::actionRequested);
        auto *actions = window.findChild<UI::ActionSystem *>();
        QVERIFY(actions);
#ifdef OURPAINT_WASM
        window.showEditor();
        QTRY_VERIFY(window.isActiveWindow());
#else
        window.showStartPage();
        QTRY_VERIFY(window.isActiveWindow());
        auto *input = window.findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::ProjectSearchInput));
        QVERIFY(input);
        input->setFocus();
        QTest::keyClicks(input, "50");
        QCOMPARE(input->text(), QStringLiteral("50"));
        QCOMPARE(spy.size(), 0);
        input->clear();
#endif
        QTest::keySequence(&window, QKeySequence::New);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.takeFirst().first().value<UI::ActionRequest>().id, UI::ActionId::CreateDocument);

        window.showDocument({17, {}, QStringLiteral("Part")});
#ifdef OURPAINT_WASM
        constexpr auto single = UI::ActionId::DownloadDocument;
        constexpr auto all = UI::ActionId::DownloadAllDocuments;
#else
        constexpr auto single = UI::ActionId::SaveDocument;
        constexpr auto all = UI::ActionId::SaveAllDocuments;
#endif
        window.setDocumentActionEnabled(17, single, true);
        window.setDocumentActionEnabled(17, all, true);
        window.setFocus();
        QCoreApplication::processEvents();
        const auto *fileMenu = window.findChild<QMenu *>(UI::objectNameFor(UI::WidgetName::FileMenu));
        QVERIFY(fileMenu);
        for (const auto id : {single, all}) {
            auto *action = actions->action(id);
            QVERIFY(action && fileMenu->actions().contains(action));
            QVERIFY(!action->icon().isNull());
            action->trigger();
            QCOMPARE(spy.size(), 1);
            const auto request = spy.takeFirst().first().value<UI::ActionRequest>();
            QCOMPARE(request.id, id);
            QVERIFY(std::holds_alternative<std::monostate>(request.payload));
        }
        QTest::keySequence(&window, QKeySequence::Save);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.takeFirst().first().value<UI::ActionRequest>().id, single);
        QTest::keySequence(&window, QKeySequence(QStringLiteral("Ctrl+Shift+S")));
        QCOMPARE(spy.size(), 1);
        QCOMPARE(spy.takeFirst().first().value<UI::ActionRequest>().id, all);
        QVERIFY(!actions->action(UI::ActionId::Undo)->isEnabled());
        window.setDocumentActionEnabled(18, UI::ActionId::Undo, true);
        QVERIFY(!actions->action(UI::ActionId::Undo)->isEnabled());
        for (const auto id : {UI::ActionId::Undo, UI::ActionId::Redo}) {
            window.setDocumentActionEnabled(17, id, true);
            auto *action = actions->action(id);
            QVERIFY(action->isEnabled());
            const auto buttonName = id == UI::ActionId::Undo
                                        ? UI::ButtonName::EditorUndo
                                        : UI::ButtonName::EditorRedo;
            auto *button = window.findChild<UI::ToolButton *>(UI::objectNameFor(buttonName));
            QVERIFY(button && button->isEnabled());
            button->click();
            QCOMPARE(spy.size(), 1);
            QCOMPARE(spy.takeFirst().first().value<UI::ActionRequest>().id, id);
            QTest::keySequence(&window, action->shortcut());
            QCOMPARE(spy.size(), 1);
            const auto request = spy.takeFirst().first().value<UI::ActionRequest>();
            QCOMPARE(request.id, id);
            QVERIFY(std::holds_alternative<std::monostate>(request.payload));
        }

        auto *tools = window.findChild<UI::ToolsWidget *>();
        QVERIFY(tools);
        tools->setStackPage(UI::ToolStackPage::Appearance);
        for (const auto type : UI::USER_CONSTRAINT_ORDER) {
            QTest::keySequence(&window, UI::constraintShortcut(type));
            QCOMPARE(spy.size(), 1);
            const auto request = spy.takeFirst().first().value<UI::ActionRequest>();
            QCOMPARE(request.id, UI::ActionId::ActivateSketchAction);
            QCOMPARE(std::get<UI::SketchAction>(request.payload), UI::SketchAction(type));
            tools->setToolButtonsHighlighted({std::get<UI::SketchAction>(request.payload)}, true);
            auto *button = window.findChild<UI::ToolActionButton *>(UI::objectNameFor(type));
            QVERIFY(button && button->isChecked());
            QCOMPARE(tools->stackPage(), UI::ToolStackPage::Sketching);
        }
        window.closeDocumentTab(17);
#ifdef OURPAINT_WASM
        QCOMPARE(window.centralWidget()->objectName(), UI::objectNameFor(UI::WidgetName::EditorPage));
#else
        auto *stack = window.findChild<QStackedWidget *>(UI::objectNameFor(UI::WidgetName::PageStack));
        QVERIFY(stack);
        QCOMPARE(stack->currentWidget()->objectName(), UI::objectNameFor(UI::WidgetName::StartPage));
#endif
        QTest::keyClick(&window, Qt::Key_0);
        QCOMPARE(spy.size(), 0);
    }

#ifdef OURPAINT_WASM
    void downloadsRequireConfirmationBeforeEmitting() {
        UI::UIManager manager;
        const UI::DocumentInfo document{29, {}, QStringLiteral("Part")};
        QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
        manager.showDocument(document);

        UI::MainWindow *window = nullptr;
        for (auto *widget : QApplication::topLevelWidgets()) {
            auto *candidate = qobject_cast<UI::MainWindow *>(widget);
            if (candidate && candidate->isVisible()) {
                window = candidate;
                break;
            }
        }
        QVERIFY(window);
        for (const auto id : {UI::ActionId::DownloadDocument, UI::ActionId::DownloadAllDocuments}) {
            manager.setDocumentActionEnabled(document.id, id, true);
            const auto openPanel = [window, id]() {
                window->dispatchAction({id, {}});
                return window->findChild<QWidget *>(
                    UI::objectNameFor(UI::WidgetName::DownloadConfirmationPanel));
            };
            QPointer<QWidget> panel = openPanel();
            QVERIFY(panel && panel->isVisible());
            QCOMPARE(requests.size(), 0);
            QVERIFY(openPanel() == panel.data());

            for (const auto& buttonName : {QStringLiteral("ui.dialog.reject"),
                                           QStringLiteral("ui.dialog.cancel")}) {
                auto *dismiss = panel->findChild<QPushButton *>(buttonName);
                QVERIFY(dismiss);
                dismiss->click();
                QCOMPARE(requests.size(), 0);
                QTRY_VERIFY(panel.isNull());
                panel = openPanel();
                QVERIFY(panel && panel->isVisible());
            }

            auto *confirm = panel->findChild<QPushButton *>(QStringLiteral("ui.dialog.accept"));
            QVERIFY(confirm);
            confirm->click();
            QCOMPARE(requests.size(), 1);
            const auto request = requests.takeFirst().first().value<UI::ActionRequest>();
            QCOMPARE(request.id, id);
            if (id == UI::ActionId::DownloadDocument) {
                const auto *requestedDocument = std::get_if<UI::DocumentID>(&request.payload);
                QVERIFY(requestedDocument);
                QCOMPARE(*requestedDocument, document.id);
            } else {
                QVERIFY(std::holds_alternative<std::monostate>(request.payload));
            }
            QTRY_VERIFY(panel.isNull());
        }
    }
#endif

    void uiManagerControlsUndoRedoAndEmitsRequests() {
        UI::UIManager manager;
        const UI::DocumentInfo document{29, {}, QStringLiteral("Part")};
        QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
        manager.showDocument(document);

        UI::MainWindow *window = nullptr;
        for (auto *widget : QApplication::topLevelWidgets()) {
            auto *candidate = qobject_cast<UI::MainWindow *>(widget);
            if (candidate && candidate->isVisible()) {
                window = candidate;
                break;
            }
        }
        QVERIFY(window);

        auto *undo = window->findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::EditorUndo));
        auto *redo = window->findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::EditorRedo));
        QVERIFY(undo && redo);
        manager.setUndoRedoEnabled(document.id, true, false);
        QVERIFY(undo->isEnabled());
        QVERIFY(!redo->isEnabled());
        undo->click();
        QCOMPARE(requests.size(), 1);
        auto request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::Undo);
        QVERIFY(std::holds_alternative<std::monostate>(request.payload));

        manager.setUndoRedoEnabled(document.id, false, true);
        QVERIFY(!undo->isEnabled());
        QVERIFY(redo->isEnabled());
        redo->click();
        QCOMPARE(requests.size(), 1);
        request = requests.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::Redo);
        QVERIFY(std::holds_alternative<std::monostate>(request.payload));
    }

    void editorWindowsShareDefaultAndMinimumSize() {
        const QSize expectedDefault(UI::Metrics::APPLICATION_WINDOW_DEFAULT_WIDTH,
                                    UI::Metrics::APPLICATION_WINDOW_DEFAULT_HEIGHT);
        const QSize expectedMinimum(UI::Metrics::APPLICATION_WINDOW_MINIMUM_WIDTH,
                                    UI::Metrics::APPLICATION_WINDOW_MINIMUM_HEIGHT);
        UI::MainWindow mainWindow;
#ifndef OURPAINT_WASM
        UI::LightEditorWindow lightEditor({29, {}, QStringLiteral("Part")});
#endif

        QCOMPARE(mainWindow.size(), expectedDefault);
#ifndef OURPAINT_WASM
        QCOMPARE(lightEditor.size(), expectedDefault);
#endif
        QCOMPARE(mainWindow.minimumSize(), expectedMinimum);
#ifndef OURPAINT_WASM
        QCOMPARE(lightEditor.minimumSize(), expectedMinimum);
#endif
    }

    void translationsUpdateActionsAndPanels() {
        UI::MainWindow window;
        window.showDocument({22, {}, QStringLiteral("Part")});
        auto *actions = window.findChild<UI::ActionSystem *>();
        QVERIFY(actions);
#ifdef OURPAINT_WASM
        constexpr auto actionId = UI::ActionId::DownloadDocument;
        constexpr auto textId = UI::TextId::FileDownload;
        auto *downloadAll = actions->action(UI::ActionId::DownloadAllDocuments);
        QVERIFY(downloadAll);
#else
        constexpr auto actionId = UI::ActionId::OpenDocumentFile;
        constexpr auto textId = UI::TextId::FileOpen;
#endif
        auto *action = actions->action(actionId);
        QVERIFY(action);
        for (const auto language : {UI::UiLanguage::Russian, UI::UiLanguage::Belarusian, UI::UiLanguage::English}) {
            QVERIFY(UI::TranslationManager::instance().setLanguage(language));
            QTRY_COMPARE(action->text(), UI::TranslationManager::translatedText(textId));
#ifdef OURPAINT_WASM
            QTRY_COMPARE(downloadAll->text(), UI::TranslationManager::translatedText(UI::TextId::FileDownloadAll));
#endif
        }
        for (const auto theme : {UI::ThemeVariant::Main, UI::ThemeVariant::Light, UI::ThemeVariant::Dark}) {
            UI::AppTheme::applyTo(*qApp, theme);
            QApplication::processEvents();
            const auto& colors = UI::AppTheme::palette(theme);
            auto *renderHost = window.findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::RenderHost));
            QVERIFY(renderHost);
            QCOMPARE(renderHost->palette().color(QPalette::Window), colors.renderBackground);
            for (const auto name : {UI::WidgetName::Console, UI::WidgetName::ConstructionTree}) {
                auto *widget = window.findChild<QWidget *>(UI::objectNameFor(name));
                QVERIFY(widget);
                QCOMPARE(widget->palette().color(QPalette::Base), colors.panelBackground);
            }
        }
    }

    void overflowKeepsToolsInteractive() {
        UI::MainWindow window;
        window.resize(480, 520);
        window.showDocument({23, {}, QStringLiteral("Part")});
        QTRY_VERIFY(window.isActiveWindow());
        auto *tools = window.findChild<UI::ToolsWidget *>();
        QVERIFY(tools);
        auto *more = tools->findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::OverflowButtons));
        QVERIFY(more && more->isVisible());
        more->click();
        auto *panel = window.findChild<UI::ToolOverflowPanel *>(UI::objectNameFor(
            UI::WidgetName::ResponsiveToolStripOverflowPanel));
        if (!panel || !panel->isVisible()) {
            for (auto *candidate : window.findChildren<UI::ToolOverflowPanel *>()) {
                if (candidate->isVisible()) {
                    panel = candidate;
                }
            }
        }
        QVERIFY(panel && panel->isVisible());
        QVERIFY(panel->findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::ResponsiveToolStripSeparator)));
        QSignalSpy spy(&window, &UI::MainWindow::actionRequested);
        const auto type = UI::ConstraintType::CurvatureG3;
        QTest::keySequence(&window, UI::constraintShortcut(type));
        QCOMPARE(spy.size(), 1);
        const auto request = spy.takeFirst().first().value<UI::ActionRequest>();
        QCOMPARE(request.id, UI::ActionId::ActivateSketchAction);
        tools->setToolButtonsHighlighted({std::get<UI::SketchAction>(request.payload)}, true);
        auto *button = panel->findChild<UI::ToolActionButton *>(UI::objectNameFor(type));
        QVERIFY(button && button->isChecked());
        button->click();
        QCOMPARE(spy.size(), 1);
        QVERIFY(panel->isHidden());
        for (int i = 0; i < 50; ++i) {
            window.resize(450 + (i * 73) % 850, 520);
        }
        window.resize(1100, 520);
        QVERIFY(!more->isVisible());
        QVERIFY(button->isVisible());
        QVERIFY(button->isChecked());
    }

    void pendingTabPublishesAssignedId() {
        UI::MainWindow window;
#ifdef OURPAINT_WASM
        window.showEditor();
#else
        window.showEditorPage();
#endif
        QSignalSpy active(&window, &UI::MainWindow::activeDocumentChanged);
        auto *add = window.findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
        QVERIFY(add);
        add->click();
        window.createDocumentTab({37, {}, QStringLiteral("Example")});
        QVERIFY(!active.isEmpty());
        QCOMPARE(active.last().first().toULongLong(), 37);
    }

    void parameterValidation() {
        UI::ParameterInputPanel panel(42, UI::ConstraintType::Radius);
        auto *input = panel.findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::ParameterValueInput));
        QVERIFY(input);
        for (const auto *value : {"0", "0.01", "100", "3,5"}) {
            input->setText(QString::fromLatin1(value));
            QVERIFY(input->hasAcceptableInput());
        }
        for (const auto *value : {"", "001", "0.", "x", "2,3.4", "1e2"}) {
            input->setText(QString::fromLatin1(value));
            QVERIFY(!input->hasAcceptableInput());
        }
    }

#ifndef OURPAINT_WASM
    void refreshKeepsProjectRows() {
        UI::DocumentLoaderWidget loader;
        loader.setDocuments({{QStringLiteral("One"), QStringLiteral("Projects/A.ourp")},
                             {QStringLiteral("Two"), QStringLiteral("Projects/B.ourp")}});
        const auto rows = loader.findChildren<UI::DocumentFileWidget *>();
        QCOMPARE(rows.size(), 2);
        for (auto *row : rows) {
            const auto *deleteButton = row->findChild<UI::ToolButton *>(
                QStringLiteral("ui.button.document.delete"));
            const auto *editButton = row->findChild<UI::ToolButton *>(
                QStringLiteral("ui.button.document.edit"));
            QVERIFY(deleteButton);
            QVERIFY(editButton);
        }
        QPointer<UI::DocumentFileWidget> first = rows.first();
        QPointer<UI::DocumentFileWidget> second = rows.last();
        loader.setDocuments({{QStringLiteral("Updated"), QStringLiteral("Projects/B.ourp")},
                             {QStringLiteral("Duplicate"), QStringLiteral("Projects/B.ourp")}, {}});
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(!first);
        QVERIFY(second);
        QCOMPARE(loader.findChildren<UI::DocumentFileWidget *>().size(), 1);
        const auto *name = second->findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::DocumentFileName));
        QVERIFY(name);
        QCOMPARE(name->text(), QStringLiteral("Updated"));
        const auto *path = second->findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::DocumentFilePath));
        QVERIFY(path);
        QCOMPARE(path->toolTip(), QStringLiteral("Projects/B.ourp"));
        QSignalSpy selected(&loader, &UI::DocumentLoaderWidget::documentOpenRequested);
        QTest::mouseClick(second, Qt::LeftButton);
        QCOMPARE(selected.count(), 1);
        QCOMPARE(selected.first()[0].toString(), QStringLiteral("Projects/B.ourp"));
    }
#endif

    void notificationSequence() {
        UI::UIManager manager;
#ifdef OURPAINT_WASM
        manager.showEditor();
#else
        manager.showStartPage();
#endif
        UI::NotificationManager notifications(manager);
        notifications.enqueue(QStringLiteral("First"));
        notifications.enqueue(QStringLiteral("Second"));
        UI::NotificationToast *toast = nullptr;
        for (auto *window : QApplication::topLevelWidgets()) {
            if (auto *candidate = window->findChild<UI::NotificationToast *>(); candidate && candidate->isVisible()) {
                toast = candidate;
                break;
            }
        }
        QVERIFY(toast);
        QPointer<QLabel> label = toast->findChild<QLabel *>();
        QVERIFY(label);
        QCOMPARE(label->text(), QStringLiteral("First"));
        QTRY_VERIFY_WITH_TIMEOUT(label && label->text() == QStringLiteral("Second"), 4500);
        notifications.setEnabled(false);
        QVERIFY(!toast->isVisible());
        notifications.enqueue(QStringLiteral("Ignored"));
        QVERIFY(!toast->isVisible());
    }

    void pageRendering() {
        UI::MainWindow window;
        window.resize(1040, 640);
        const QString output = qEnvironmentVariable("OURPAINT_PREVIEWS");
        const auto capture = [&output](QWidget& widget, const QString& name) {
            QApplication::processEvents();
            const auto image = widget.grab();
            QVERIFY(!image.isNull());
            if (!output.isEmpty()) {
                QVERIFY(image.save(QDir(output).filePath(name + QStringLiteral(".png"))));
            }
        };
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
#ifndef OURPAINT_WASM
        window.setStartPageDocuments({{QStringLiteral("Wheel"), QStringLiteral("Projects/Wheel.ourp")},
                                      {QStringLiteral("Frame"), QStringLiteral("Projects/Frame.ourp")}});
        window.showStartPage();
        capture(window, QStringLiteral("Start"));
#endif
        window.showDocument({1, {}, QStringLiteral("Wheel")});
        window.showDocument({2, {}, QStringLiteral("Frame")});
        auto *tabs = window.findChild<UI::TabPanelWidget *>();
        QVERIFY(tabs && tabs->activeTab());
        QTRY_COMPARE(tabs->activeTab()->visibleRegion().boundingRect(), tabs->activeTab()->rect());
        capture(window, QStringLiteral("Editor"));
        auto *settings = window.findChild<UI::SettingsPanel *>();
        QVERIFY(settings);
#ifndef OURPAINT_WASM
        auto demoSettings = settings->getSettings();
        demoSettings.setDefaultProjectsDirectory(QStringLiteral("Projects"));
        demoSettings.setDefaultScriptsDirectory(QStringLiteral("Projects/Scripts"));
        settings->setSettings(demoSettings);
#endif
        settings->show();
        capture(*settings, QStringLiteral("Settings"));
        auto *snap = settings->findChild<QPushButton *>(UI::objectNameFor(UI::WidgetName::SettingsSnapCategoryButton));
        QVERIFY(snap);
        snap->click();
        capture(*settings, QStringLiteral("Snap"));
        settings->hide();
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Light);
        capture(window, QStringLiteral("Light"));
    }

    void settingsBindingsSynchronizeOnce() {
        UI::SettingsPanel panel;
        UI::SettingsData settings;
        settings.setLanguage(UI::UiLanguage::English);
        settings.setGridEnabled(true);
        settings.setGridStep(1.0);
        settings.setSnapEnabled(true);
        settings.setSnapStep(1.0);
        settings.setAutomaticConstraintsEnabled(true);
        settings.setCoincidentEnabled(true);
        settings.setRaysEnabled(true);
        settings.setParallelEnabled(true);
        settings.setPerpendicularEnabled(true);
        settings.setTangentEnabled(true);
        settings.setSnapEnabled(false);
        settings.setGridEnabled(false);
        settings.setAutomaticConstraintsEnabled(false);
        settings.setSolver(UI::SolverAlgorithm::NewtonGauss);
        settings.setTheme(UI::ThemeVariant::Dark);
        settings.setGridStep(3.2);
        QSignalSpy changes(&panel, &UI::SettingsPanel::settingChanged);
        panel.setSettings(settings);
        QCOMPARE(changes.size(), 0);
        const auto controls = panel.findChildren<QCheckBox *>();
        QCOMPARE(controls.size(), 10);
        auto *grid = panel.findChild<QCheckBox *>(UI::objectNameFor(UI::WidgetName::SettingsGridCheckBox));
        auto *step = panel.findChild<QSlider *>(UI::objectNameFor(UI::WidgetName::SettingsGridStepSlider));
        QVERIFY(grid && step);
        QVERIFY(!step->isEnabled());
        QCOMPARE(step->value(), 32);
        grid->click();
        QVERIFY(step->isEnabled());
        QCOMPARE(changes.size(), 1);
        const auto change = changes.takeFirst();
        QCOMPARE(change[0].value<UI::SettingsCategory>(), UI::SettingsCategory::Snap);
        QCOMPARE(change[1].value<UI::SettingsField>(), UI::SettingsField::GridEnabled);
        QCOMPARE(change[2].toBool(), true);
        auto *solver = panel.findChild<QComboBox *>(UI::objectNameFor(UI::WidgetName::SettingsSolverCombo));
        QVERIFY(solver);
        QCOMPARE(solver->currentData().toInt(), static_cast<int>(UI::SolverAlgorithm::NewtonGauss));
        panel.show();
        for (const auto language : {UI::UiLanguage::Russian, UI::UiLanguage::Belarusian, UI::UiLanguage::English}) {
            QVERIFY(UI::TranslationManager::instance().setLanguage(language));
            QTRY_COMPARE(solver->currentText(), UI::TranslationManager::translatedText(UI::TextId::SolverNewtonGauss));
            QCOMPARE(changes.size(), 0);
        }
        solver->setCurrentIndex(0);
        QCOMPARE(changes.size(), 1);
        QCOMPARE(panel.getSettings().solver(), UI::SolverAlgorithm::ML);
    }

    void documentContextAndTextInput() {
        UI::MainWindow window;
        window.showDocument({15, {}, QStringLiteral("A")});
        QTRY_VERIFY(window.isActiveWindow());
        auto *actions = window.findChild<UI::ActionSystem *>();
        auto *tabs = window.findChild<UI::TabPanelWidget *>();
        QVERIFY(actions && tabs && tabs->activeTab());
        window.setDocumentActionEnabled(15, UI::ActionId::Undo, true);
        QVERIFY(actions->action(UI::ActionId::Undo)->isEnabled());
        window.showDocument({16, {}, QStringLiteral("B")});
        window.setDocumentActionEnabled(16, UI::ActionId::Undo, false);
        QVERIFY(!actions->action(UI::ActionId::Undo)->isEnabled());
        auto *tab = tabs->activeTab();
        tab->beginRename();
        auto *editor = tab->findChild<UI::RenameTabLineEdit *>();
        QVERIFY(editor);
        QTRY_VERIFY(editor->hasFocus());
        QSignalSpy requests(&window, &UI::MainWindow::actionRequested);
        QTest::keyClicks(editor, "0123456789");
        QCOMPARE(editor->text(), QStringLiteral("0123456789"));
        QCOMPARE(requests.size(), 0);
        QTest::keyClick(editor, Qt::Key_Escape);
        window.dispatchAction({static_cast<UI::ActionId>(-1), {}});
        window.dispatchAction({UI::ActionId::ActivateSketchAction,
                               UI::SketchAction{static_cast<UI::ConstraintType>(-1)}});
        QCOMPARE(requests.size(), 0);
        window.closeDocumentTab(16);
        window.closeDocumentTab(15);
#ifndef OURPAINT_WASM
        QVERIFY(!actions->action(UI::ActionId::SaveDocument)->isEnabled());
#endif
    }

    void settingsSliderGeometryAndBinding() {
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
        UI::SettingsPanel panel;
        UI::SettingsData settings;
        settings.setGridEnabled(true);
        settings.setGridStep(1.0);
        settings.setSnapStep(1.0);
        panel.setSettings(settings);
        auto *slider = panel.findChild<QSlider *>(UI::objectNameFor(UI::WidgetName::SettingsGridStepSlider));
        QVERIFY(slider);
        slider->resize(240, 22);
        QStyleOptionSlider option;
        option.initFrom(slider);
        option.orientation = Qt::Horizontal;
        option.minimum = slider->minimum();
        option.maximum = slider->maximum();
        for (const int value : {option.minimum, slider->value(), option.maximum}) {
            option.sliderPosition = value;
            const auto handle = slider->style()->subControlRect(QStyle::CC_Slider, &option,
                                                                 QStyle::SC_SliderHandle, slider);
            QVERIFY(slider->rect().contains(handle));
            QCOMPARE(handle.center().y(), slider->rect().center().y());
            QCOMPARE(slider->style()->hitTestComplexControl(QStyle::CC_Slider, &option, handle.center(), slider),
                     QStyle::SC_SliderHandle);
        }
        QSignalSpy changed(&panel, &UI::SettingsPanel::settingChanged);
        QTest::keyClick(slider, Qt::Key_Right);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(panel.getSettings().gridStep(), static_cast<double>(slider->value()));
    }

    void constraintRenderingSetting() {
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
        UI::SettingsPanel panel;
        auto *checkBox = panel.findChild<QCheckBox *>(
            UI::objectNameFor(UI::WidgetName::SettingsHideConstraintRenderingCheckBox));
        QVERIFY(checkBox);
        QVERIFY(!panel.getSettings().hideConstraintRendering());

        QSignalSpy changed(&panel, &UI::SettingsPanel::settingChanged);
        checkBox->click();

        QVERIFY(panel.getSettings().hideConstraintRendering());
        QCOMPARE(changed.count(), 1);
    }

    void toolMenuSelectionAndTranslation() {
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
        UI::ToolsWidget tools;
        tools.resize(1000, 40);
        tools.show();
        QApplication::processEvents();
        auto *line = tools.findChild<UI::ToolMenuButton *>(UI::objectNameFor(UI::PrimitiveType::Line));
        QVERIFY(line);
        QCOMPARE(line->toolTip(), QStringLiteral("Line"));
        const auto buttonCount = tools.findChildren<QToolButton *>().size();
        QTest::mouseClick(line, Qt::LeftButton);
        QVERIFY(!line->isChecked());
        tools.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Line}}, true);
        QVERIFY(line->isChecked());
        tools.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Line}}, false);
        QVERIFY(!line->isChecked());

        auto *angleButton = tools.findChild<UI::ToolActionButton *>(
            UI::objectNameFor(UI::ConstraintType::Angle));
        auto *distanceAction = tools.findChild<QAction *>(
            UI::objectNameFor(UI::ConstraintType::Distance));
        QVERIFY(angleButton && distanceAction);
        tools.setConstraintButtonsVisible({UI::ConstraintType::Angle}, false);
        QVERIFY(angleButton->isHidden());
        tools.setConstraintButtonsVisible({UI::ConstraintType::Angle}, true);
        QVERIFY(!angleButton->isHidden());
        tools.setConstraintButtonsVisible({UI::ConstraintType::Distance}, false);
        QVERIFY(!distanceAction->isVisible());
        tools.setConstraintButtonsVisible({UI::ConstraintType::Distance}, true);
        QVERIFY(distanceAction->isVisible());

        QTest::mouseClick(line, Qt::RightButton);
        auto *menu = line->findChild<UI::BaseToolsMenu *>();
        QVERIFY(menu);
        QVERIFY(menu->isWindow());
        QTRY_VERIFY(menu->isVisible());
        QVERIFY(menu->windowFlags().testFlag(Qt::FramelessWindowHint));
        QVERIFY(menu->testAttribute(Qt::WA_TranslucentBackground));
        QVERIFY(menu->hasMouseTracking());
        QCOMPARE(menu->actions().size(), 2);
        auto *choice = menu->actions().at(1);
        const QRect row = menu->actionGeometry(choice);
        const QPoint hoverSample = QPoint(row.right() - 8, row.center().y()) * menu->devicePixelRatioF();
        const QColor beforeHover = menu->grab().toImage().pixelColor(hoverSample);
        QTest::mouseMove(menu, row.center());
        QTRY_COMPARE(menu->activeAction(), choice);
        QVERIFY(menu->grab().toImage().pixelColor(hoverSample) != beforeHover);
        QTest::mouseClick(menu, Qt::LeftButton, Qt::NoModifier, row.center());
        QTRY_VERIFY(!menu->isVisible());
        QCOMPARE(std::get<UI::PrimitiveType>(line->action()), UI::PrimitiveType::Polyline);
        QCOMPARE(line->toolTip(), QStringLiteral("Polyline"));
        QCOMPARE(line->icon().pixmap(18, 18).toImage(),
                 QIcon(UI::iconResourcePath(UI::PrimitiveType::Polyline)).pixmap(18, 18).toImage());
        QTest::mouseClick(line, Qt::LeftButton);
        QCOMPARE(tools.findChildren<QToolButton *>().size(), buttonCount);
        QVERIFY(UI::TranslationManager::instance().setLanguage(UI::UiLanguage::Russian));
        QTRY_COMPARE(line->toolTip(), QStringLiteral("Ломаная"));
        for (auto *button : tools.findChildren<UI::ToolActionButton *>()) {
            if (std::holds_alternative<UI::ConstraintType>(button->action())) {
                QVERIFY(button->toolTip().isEmpty());
            } else {
                QVERIFY(!button->toolTip().isEmpty());
            }
        }
    }

    void toolsBackgroundOnFirstDisplay() {
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
        UI::ToolsWidget tools;
        tools.resize(1000, 40);
        tools.show();
        QApplication::processEvents();
        QCOMPARE(tools.palette().color(QPalette::Window).alpha(), 0);
        auto *button = tools.findChild<UI::ToolActionButton *>();
        QVERIFY(button);
        QTest::mouseClick(button, Qt::LeftButton);
        QCOMPARE(tools.palette().color(QPalette::Window).alpha(), 0);
        tools.setStackPage(UI::ToolStackPage::Appearance);
        QCOMPARE(tools.palette().color(QPalette::Window).alpha(), 0);
        tools.setStackPage(UI::ToolStackPage::Sketching);
        QCOMPARE(tools.palette().color(QPalette::Window).alpha(), 0);
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Dark);
        QApplication::processEvents();
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Main);
        QApplication::processEvents();
        QCOMPARE(tools.palette().color(QPalette::Window).alpha(), 0);
    }

    void documentTabsCreateActivateRenameAndClose() {
        UI::TabPanelWidget panel;
        panel.resize(900, UI::Metrics::DOCUMENT_TABS_HEIGHT);
        panel.show();
        QApplication::processEvents();

        QSignalSpy renameRequested(&panel, &UI::TabPanelWidget::documentRenameRequested);
        QSignalSpy creationRequested(&panel, &UI::TabPanelWidget::documentCreationRequested);
        QSignalSpy closeRequested(&panel, &UI::TabPanelWidget::documentCloseRequested);
#ifndef OURPAINT_WASM
        QSignalSpy deleteRequested(&panel, &UI::TabPanelWidget::documentDeleteRequested);
        QSignalSpy tabsEmpty(&panel, &UI::TabPanelWidget::documentTabsEmpty);
#endif

        const UI::DocumentInfo firstInfo{101, QStringLiteral("/projects/first.ourp"),
                                         QStringLiteral("First document")};
        const UI::DocumentInfo secondInfo{102, QStringLiteral("/projects/second.ourp"),
                                          QStringLiteral("Second document")};
        UI::DocumentTabWidget *firstTab = panel.addDocumentTab(firstInfo);
        UI::DocumentTabWidget *secondTab = panel.addDocumentTab(secondInfo);
        QVERIFY(firstTab);
        QVERIFY(secondTab);
        QTRY_COMPARE(secondTab->geometry().left(),
                     firstTab->geometry().right() + 1 + UI::Metrics::DOCUMENT_TAB_SPACING);
        QCOMPARE(panel.activeTab(), secondTab);
        QVERIFY(secondTab->isActive());
        QVERIFY(!firstTab->isActive());

        QCOMPARE(panel.addDocumentTab(firstInfo), firstTab);
        QCOMPARE(panel.findChildren<UI::DocumentTabWidget *>().size(), 2);
        QCOMPARE(panel.activeTab(), firstTab);

        QTest::mouseClick(secondTab->nameButton(), Qt::LeftButton);
        QCOMPARE(panel.activeTab(), secondTab);
        QVERIFY(secondTab->isActive());
        QVERIFY(!firstTab->isActive());

        firstTab->beginRename();
        auto *renameEditor = firstTab->findChild<UI::RenameTabLineEdit *>(
            UI::objectNameFor(UI::WidgetName::RenameTabLineEdit));
        QVERIFY(renameEditor);
        renameEditor->setText(QStringLiteral("Renamed document"));
        QTest::keyClick(renameEditor, Qt::Key_Return);
        QCOMPARE(renameRequested.count(), 1);
        QCOMPARE(renameRequested.at(0).at(0).toULongLong(), firstInfo.id);
        QCOMPARE(renameRequested.at(0).at(1).toString(), QStringLiteral("Renamed document"));
        panel.renameDocumentTab(firstInfo.id, QStringLiteral("Renamed document"));
        QCOMPARE(firstTab->title(), QStringLiteral("Renamed document"));

        QPointer<UI::DocumentTabWidget> secondGuard(secondTab);
        auto *secondCloseButton = secondTab->findChild<QToolButton *>(
            UI::objectNameFor(UI::WidgetName::DocumentTabCloseButton));
        QVERIFY(secondCloseButton);
        QTest::mouseClick(secondCloseButton, Qt::LeftButton);
        QCOMPARE(closeRequested.count(), 1);
        QCOMPARE(closeRequested.at(0).at(0).toULongLong(), secondInfo.id);
        panel.closeDocumentTab(secondInfo.id);
        QCOMPARE(panel.activeTab(), firstTab);
        QTRY_VERIFY(secondGuard.isNull());

        QPointer<UI::DocumentTabWidget> firstGuard(firstTab);
#ifdef OURPAINT_WASM
        bool menuSeen = false;
        QStringList actions;
        QTimer::singleShot(0, [&]() {
            if (auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
                menuSeen = true;
                for (auto *action : menu->actions()) {
                    actions.append(action->text());
                }
                menu->close();
            }
        });
        QContextMenuEvent contextMenu(QContextMenuEvent::Mouse, firstTab->nameButton()->rect().center(),
                                      firstTab->nameButton()->mapToGlobal(
                                          firstTab->nameButton()->rect().center()));
        QApplication::sendEvent(firstTab->nameButton(), &contextMenu);
        QVERIFY(menuSeen);
        QVERIFY(!actions.contains(QCoreApplication::translate("UI", "Delete tab")));
        QVERIFY(actions.contains(UI::TranslationManager::translatedText(UI::TextId::TabClose)));
#else
        // Confirming delete requests controller removal; the UI removes the tab after that response.
        QTimer::singleShot(0, [&panel]() {
            auto *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            if (!menu || menu->actions().size() < 3) {
                if (menu) {
                    menu->close();
                }
                return;
            }
            QAction *deleteAction = menu->actions().at(2);
            const QPoint position = menu->actionGeometry(deleteAction).center();
            QTest::mouseClick(menu, Qt::LeftButton, Qt::NoModifier, position);
        });
        QContextMenuEvent contextMenu(QContextMenuEvent::Mouse, firstTab->nameButton()->rect().center(),
                                      firstTab->nameButton()->mapToGlobal(
                                          firstTab->nameButton()->rect().center()));
        QApplication::sendEvent(firstTab->nameButton(), &contextMenu);

        QWidget *confirmation = panel.findChild<QWidget *>(
            UI::objectNameFor(UI::WidgetName::DocumentDeleteConfirmationPanel));
        QTRY_VERIFY(confirmation && confirmation->isVisible());
        QPushButton *confirmButton = nullptr;
        const QString yesText = UI::TranslationManager::translatedText(UI::TextId::ConfirmYes);
        for (QPushButton *button : confirmation->findChildren<QPushButton *>()) {
            if (button->text() == yesText) {
                confirmButton = button;
                break;
            }
        }
        QVERIFY(confirmButton);
        QTest::mouseClick(confirmButton, Qt::LeftButton);
        QCOMPARE(deleteRequested.count(), 1);
        QCOMPARE(deleteRequested.at(0).at(0).toULongLong(), firstInfo.id);
#endif
        panel.closeDocumentTab(firstInfo.id);
        QCOMPARE(panel.activeTab(), nullptr);
#ifndef OURPAINT_WASM
        QCOMPARE(tabsEmpty.count(), 1);
#endif
        QTRY_VERIFY(firstGuard.isNull());

        QTest::mouseClick(panel.findChild<UI::ToolButton *>(QStringLiteral("ui.button.documentTabs.add")),
                          Qt::LeftButton);
        auto *pendingTab = panel.findChild<UI::DocumentTabWidget *>();
        QVERIFY(pendingTab);
        QCOMPARE(pendingTab->document().id, UI::DocumentID{0});
        auto *pendingName = pendingTab->findChild<UI::RenameTabLineEdit *>(
            UI::objectNameFor(UI::WidgetName::RenameTabLineEdit));
        QVERIFY(pendingName);
        QTest::mouseClick(panel.findChild<UI::ToolButton *>(QStringLiteral("ui.button.documentTabs.add")),
                          Qt::LeftButton);
        QCOMPARE(panel.findChildren<UI::DocumentTabWidget *>().size(), 1);
        pendingName->setText(QStringLiteral("New document"));
        QTest::keyClick(pendingName, Qt::Key_Return);
        QCOMPARE(creationRequested.count(), 1);
        QCOMPARE(creationRequested.first().first().toString(), QStringLiteral("New document"));
        const UI::DocumentInfo newInfo{103, QStringLiteral("/projects/new.ourp"),
                                       QStringLiteral("New document")};
        panel.createDocumentTab(newInfo);
        QCOMPARE(pendingTab->document().id, newInfo.id);
        QCOMPARE(pendingTab->title(), newInfo.name);
        QCOMPARE(panel.activeTab(), pendingTab);

        QPointer<UI::DocumentTabWidget> newTabGuard(pendingTab);
        panel.closeDocumentTab(newInfo.id);
        QCOMPARE(panel.activeTab(), nullptr);
#ifndef OURPAINT_WASM
        QCOMPARE(tabsEmpty.count(), 2);
#endif
        QTRY_VERIFY(newTabGuard.isNull());
    }

#ifdef OURPAINT_WASM
    void dragReordersWithoutDetaching() {
#else
    void dragReordersDocksAndDetaches() {
#endif
        UI::TabPanelWidget panel;
        panel.resize(680, UI::Metrics::DOCUMENT_TABS_HEIGHT);
        auto *first = panel.addDocumentTab({1, {}, QStringLiteral("First")});
        auto *second = panel.addDocumentTab({2, {}, QStringLiteral("Second")});
        auto *add = panel.findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
        QVERIFY(first && second && add);
        panel.show();
        QTRY_VERIFY(!second->visibleRegion().isEmpty());
        auto *button = first->nameButton();
        const int rightEdge = add->x();
        const QPoint end = panel.mapToGlobal(QPoint(rightEdge - 4, panel.height() / 2));
        QTest::mousePress(button, Qt::LeftButton);
        QTest::mouseRelease(button, Qt::LeftButton, Qt::NoModifier, button->mapFromGlobal(end));
        QTRY_VERIFY(second->x() < first->x());
        QCOMPARE(panel.activeTab(), first);
#ifdef OURPAINT_WASM
        const QPoint center = button->rect().center();
        const QPoint outside = button->mapToGlobal(center) + QPoint(0, 140);
        QTest::mousePress(button, Qt::LeftButton, Qt::NoModifier, center);
        QMouseEvent move(QEvent::MouseMove, button->mapFromGlobal(outside), outside,
                         Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(button, &move);
        QTest::mouseRelease(button, Qt::LeftButton, Qt::NoModifier, button->mapFromGlobal(outside));
        QVERIFY(!first->isHidden());
        QCOMPARE(panel.activeTab(), first);
        QCOMPARE(panel.findChildren<UI::DocumentTabWidget *>().size(), 2);
#else
        QSignalSpy detached(&panel, &UI::TabPanelWidget::documentTabDetached);
        const QPoint outside = panel.mapToGlobal(QPoint(50, panel.height() + 140));
        const auto dragOutside = [&] {
            QTest::mousePress(button, Qt::LeftButton);
            QMouseEvent move(QEvent::MouseMove, button->mapFromGlobal(outside), outside,
                             Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
            QApplication::sendEvent(button, &move);
        };
        dragOutside();
        QVERIFY(first->isHidden());
        QTRY_VERIFY(add->x() < rightEdge);
        QTest::mouseRelease(button, Qt::LeftButton, Qt::NoModifier, button->mapFromGlobal(end));
        QTRY_VERIFY(!first->isHidden());
        QTRY_COMPARE(add->x(), rightEdge);
        QCOMPARE(detached.count(), 0);
        dragOutside();
        QTest::mouseRelease(button, Qt::LeftButton, Qt::NoModifier, button->mapFromGlobal(outside));
        QCOMPARE(detached.count(), 1);
        QCOMPARE(detached.first()[0].toULongLong(), 1);
        QCOMPARE(panel.activeTab(), second);
        QTRY_VERIFY(add->x() < rightEdge);
#endif
    }

    void manyTabsKeepAddButtonVisible() {
        UI::TabPanelWidget panel;
        panel.resize(420, UI::Metrics::DOCUMENT_TABS_HEIGHT);
        panel.show();
        auto *add = panel.findChild<UI::ToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
        QVERIFY(add);
        const QString name(180, QLatin1Char('X'));
        auto *first = panel.addDocumentTab({1, {}, name});
        QVERIFY(first);
        QCOMPARE(first->title(), name);
        QVERIFY(first->nameButton()->text().size() < name.size());
        for (UI::DocumentID id = 2; id <= 24; ++id) {
            panel.addDocumentTab({id, {}, QStringLiteral("Document %1").arg(id)});
        }
        auto *last = panel.activeTab();
        QVERIFY(last);
        QTRY_VERIFY(!last->visibleRegion().isEmpty());
        QCOMPARE(panel.width(), 420);
        QVERIFY(panel.rect().contains(add->geometry()));
        QVERIFY(last->mapTo(&panel, last->rect().topRight()).x() < add->x());
        panel.setActiveTab(first);
        QTRY_VERIFY(!first->visibleRegion().isEmpty());
        QVERIFY(panel.rect().contains(add->geometry()));
        QTest::mouseClick(add, Qt::LeftButton);
        QTRY_VERIFY(!panel.activeTab()->visibleRegion().isEmpty());
        QCOMPARE(panel.activeTab()->document().id, UI::DocumentID{0});
    }

    void toolbarsKeepFixedGeometryWhenWindowShrinksAndExpands() {
        UI::ToolsWidget toolsWidget;
        UI::ActionSystem actions(&toolsWidget);
        UI::EditorTopBar topBar(actions);
        toolsWidget.resize(1100, UI::Metrics::TOOLS_BAR_HEIGHT);
        topBar.resize(900, UI::Metrics::TITLE_BAR_HEIGHT);
        toolsWidget.show();
        topBar.show();
        QApplication::processEvents();

        auto *toolsStrip = static_cast<UI::ResponsiveToolStrip *>(toolsWidget.findChild<QWidget *>(
            UI::objectNameFor(UI::WidgetName::ResponsiveToolStrip)));
        auto *topBarStrip = static_cast<UI::ResponsiveToolStrip *>(topBar.findChild<QWidget *>(
            UI::objectNameFor(UI::WidgetName::ResponsiveToolStrip)));
        QVERIFY(toolsStrip);
        QVERIFY(topBarStrip);

        const auto allToolActions = toolsWidget.findChildren<UI::ToolActionButton *>();
        const auto allTopBarButtons = topBarStrip->findChildren<UI::ToolButton *>(
            QString(), Qt::FindDirectChildrenOnly);
        QVERIFY(!allToolActions.isEmpty());
        QVERIFY(!allTopBarButtons.isEmpty());

        const auto visibleToolActionCount = [&allToolActions]() {
            return std::count_if(allToolActions.cbegin(), allToolActions.cend(),
                                 [](const UI::ToolActionButton *button) {
                                     return button->isVisible();
                                 });
        };
        const auto visibleTopBarButtonCount = [&allTopBarButtons]() {
            return std::count_if(allTopBarButtons.cbegin(), allTopBarButtons.cend(),
                                 [](const UI::ToolButton *button) {
                                     return button->isVisible();
                                 });
        };
        auto *toolOverflow = toolsStrip->findChild<UI::ToolButton *>(
            QStringLiteral("ui.button.overflow"));
        auto *topBarOverflow = topBarStrip->findChild<UI::ToolButton *>(
            QStringLiteral("ui.button.overflow"));
        QVERIFY(toolOverflow);
        QVERIFY(topBarOverflow);

        const auto verifyFixedButtonSizes = [&]() {
            for (const UI::ToolActionButton *button : allToolActions) {
                if (button->width() != UI::Metrics::TOOL_ACTION_BUTTON_SIZE ||
                    button->height() != UI::Metrics::TOOL_ACTION_BUTTON_SIZE ||
                    button->iconSize() != QSize(UI::Metrics::TOOL_ACTION_ICON_SIZE,
                                                UI::Metrics::TOOL_ACTION_ICON_SIZE)) {
                    return false;
                }
            }
            for (const UI::ToolButton *button : allTopBarButtons) {
                if (button == topBarOverflow) {
                    if (button->size() != QSize(UI::Metrics::TITLE_BAR_HEIGHT,
                                                UI::Metrics::TITLE_BAR_HEIGHT) ||
                        button->iconSize() != QSize(24, 24)) {
                        return false;
                    }
                    continue;
                }
                if (button->size() != QSize(UI::Metrics::TITLE_BAR_HEIGHT,
                                            UI::Metrics::TITLE_BAR_HEIGHT) ||
                    button->iconSize() != QSize(UI::Metrics::ICON_SIZE, UI::Metrics::ICON_SIZE)) {
                    return false;
                }
            }
            return true;
        };

        const auto verifyStripSpacing = [](QWidget *strip) {
            return stripItemsKeepFixedSpacing(strip, 2);
        };

        const auto verifyAllButtonsVisible = [&]() {
            return visibleToolActionCount() == allToolActions.size() &&
                   visibleTopBarButtonCount() == allTopBarButtons.size() - 1 &&
                   !toolOverflow->isVisible() && !topBarOverflow->isVisible();
        };

        QVERIFY(verifyFixedButtonSizes());
        QVERIFY(verifyAllButtonsVisible());
        QVERIFY(verifyStripSpacing(toolsStrip));
        QVERIFY(verifyStripSpacing(topBarStrip));

        toolsWidget.resize(280, UI::Metrics::TOOLS_BAR_HEIGHT);
        topBar.resize(400, UI::Metrics::TITLE_BAR_HEIGHT);
        QApplication::processEvents();
        QVERIFY(visibleToolActionCount() < allToolActions.size());
        QVERIFY(visibleTopBarButtonCount() < allTopBarButtons.size());
        QVERIFY(toolOverflow->isVisible());
        QVERIFY(topBarOverflow->isVisible());
        QVERIFY(verifyFixedButtonSizes());
        QVERIFY(verifyStripSpacing(toolsStrip));
        QVERIFY(verifyStripSpacing(topBarStrip));

        toolsWidget.resize(1100, UI::Metrics::TOOLS_BAR_HEIGHT);
        topBar.resize(900, UI::Metrics::TITLE_BAR_HEIGHT);
        QApplication::processEvents();
        QVERIFY(verifyAllButtonsVisible());
        QVERIFY(verifyFixedButtonSizes());
        QVERIFY(verifyStripSpacing(toolsStrip));
        QVERIFY(verifyStripSpacing(topBarStrip));

        toolsWidget.resize(280, UI::Metrics::TOOLS_BAR_HEIGHT);
        topBar.resize(400, UI::Metrics::TITLE_BAR_HEIGHT);
        QApplication::processEvents();
        QVERIFY(toolOverflow->isVisible());
        QVERIFY(topBarOverflow->isVisible());
        QVERIFY(verifyFixedButtonSizes());
        QVERIFY(verifyStripSpacing(toolsStrip));
        QVERIFY(verifyStripSpacing(topBarStrip));
    }

    void init() {
        UI::AppTheme::applyTo(*qApp, UI::ThemeVariant::Dark);
        QVERIFY(UI::TranslationManager::instance().setLanguage(UI::UiLanguage::English));
    }

    void bindingsSurviveLanguageChanges() {
        QLabel label;
        auto& translator = UI::TranslationManager::instance();
        translator.registerLabel(label, UI::TextId::SettingsGeneralCategory);
        translator.registerToolTip(label, UI::TextId::CloseTooltip);
        QCOMPARE(label.text(), QStringLiteral("General"));
        QCOMPARE(label.toolTip(), QStringLiteral("Close"));

        UI::UIManager first;
        {
            UI::UIManager second;
            QVERIFY(second.setLanguage(UI::UiLanguage::Russian));
            QTRY_COMPARE(label.text(), QStringLiteral("Общие"));
            QCOMPARE(label.toolTip(), QStringLiteral("Закрыть"));
        }
        QVERIFY(first.setLanguage(UI::UiLanguage::English));
        QTRY_COMPARE(label.toolTip(), QStringLiteral("Close"));
        QCOMPARE(label.text(), QStringLiteral("General"));
    }

#ifndef OURPAINT_WASM
    void maximizeAndSwitchPages() {
        UI::MainWindow window;
        window.showStartPage();
        auto *stack = window.findChild<QStackedWidget *>();
        QVERIFY(stack);
        QCOMPARE(stack->currentWidget()->objectName(), UI::objectNameFor(UI::WidgetName::StartPage));
        auto *maximize = stack->currentWidget()->findChild<UI::ToolButton *>(QStringLiteral("ui.button.maximizeWindow"));
        QVERIFY(maximize);
        QTest::mouseClick(maximize, Qt::LeftButton);
        QTRY_VERIFY(window.isMaximized());
        window.showEditorPage();
        QCOMPARE(stack->currentWidget()->objectName(), UI::objectNameFor(UI::WidgetName::EditorPage));
        auto *topBar = stack->currentWidget()->findChild<QWidget *>(UI::objectNameFor(UI::WidgetName::EditorTopBar));
        QVERIFY(topBar);
        auto *logo = topBar->findChild<UI::ToolButton *>(QStringLiteral("ui.button.editor.logo"));
        auto *tree = topBar->findChild<UI::ToolButton *>(QStringLiteral("ui.button.editor.constructionTree"));
        auto *settings = topBar->findChild<UI::ToolButton *>(QStringLiteral("ui.button.editor.settings"));
        auto *minimize = topBar->findChild<UI::ToolButton *>(QStringLiteral("ui.button.minimizeWindow"));
        auto *close = topBar->findChild<UI::ToolButton *>(QStringLiteral("ui.button.closeWindow"));
        QVERIFY(logo && tree && settings && minimize && close);
        QCOMPARE(logo->x(), 0);
        auto *leftStrip = stack->currentWidget()->findChild<QWidget *>(
            UI::objectNameFor(UI::WidgetName::ResponsiveToolStrip));
        QVERIFY(leftStrip);
        QCOMPARE(leftStrip->x(), 0);
        QVERIFY(tree->geometry().right() < topBar->width() / 2);
        QCOMPARE(minimize->x() - settings->geometry().right() - 1, 2);
        QCOMPARE(close->geometry().right(), topBar->width() - 1);
        auto *restore = stack->currentWidget()->findChild<UI::ToolButton *>(QStringLiteral("ui.button.restoreWindow"));
        QVERIFY(restore);
        QCOMPARE(restore->toolTip(), QStringLiteral("Restore"));
        QVERIFY(UI::TranslationManager::instance().setLanguage(UI::UiLanguage::Russian));
        QTRY_COMPARE(restore->toolTip(), QStringLiteral("Восстановить"));
        QCOMPARE(restore->accessibleName(), restore->toolTip());
        restore->click();
        QTRY_VERIFY(!window.isMaximized());
        QCOMPARE(restore->toolTip(), QStringLiteral("Развернуть"));
        window.showMinimized();
        window.showStartPage();
        QVERIFY(!window.isMinimized());
    }

    void lightEditorLifetime() {
        QPointer<UI::LightEditorWindow> replacement;
        const UI::DocumentInfo document{42, QStringLiteral("/projects/forty-two.ourp"),
                                        QStringLiteral("Forty two")};
        {
            UI::UIManager manager;
            manager.createAndShowLightEditorWindowWithRenderWindow(document, nullptr);
            QPointer<UI::LightEditorWindow> first = activeLightEditor();
            QVERIFY(first);
            QSignalSpy closeRequests(&manager, &UI::UIManager::lightEditorCloseRequested);
            QSignalSpy requests(&manager, &UI::UIManager::actionRequested);
            auto *home = first->findChild<QToolButton *>(UI::objectNameFor(UI::ButtonName::LightEditorHome));
            auto *actions = first->findChild<UI::ActionSystem *>();
            QVERIFY(home && actions);
            QCOMPARE(home->defaultAction(), actions->action(UI::ActionId::ReturnDocumentToMain));
            QVERIFY(!actions->action(UI::ActionId::ToggleSettings));
            first->setDocumentActionEnabled(UI::ActionId::ReturnDocumentToMain, true);
            home->click();
            QCOMPARE(requests.size(), 1);
            const auto request = requests.first().first().value<UI::ActionRequest>();
            QCOMPARE(request.id, UI::ActionId::ReturnDocumentToMain);
            QCOMPARE(std::get<UI::DocumentID>(request.payload), document.id);
            QVERIFY(first->isVisible());
            const auto *title = first->findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::WindowTitle));
            QVERIFY(title);
            QCOMPARE(title->text(), document.name);
            QVERIFY(manager.setLanguage(UI::UiLanguage::Russian));
            QTRY_COMPARE(title->text(), document.name);
            QCOMPARE(first->windowTitle(), QStringLiteral("OurPaint Light Editor"));
            first->showMinimized();
            manager.createAndShowLightEditorWindowWithRenderWindow(document, nullptr);
            QVERIFY(!first->isMinimized());
            QVERIFY(!first->close());
            QCOMPARE(closeRequests.size(), 1);
            QVERIFY(first->isVisible());
            manager.approveLightEditorClose(document.id);
            manager.createAndShowLightEditorWindowWithRenderWindow(document, nullptr);
            replacement = activeLightEditor();
            QVERIFY(replacement && replacement != first);
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
            QVERIFY(first.isNull());
            replacement->showMinimized();
            manager.createAndShowLightEditorWindowWithRenderWindow(document, nullptr);
            QVERIFY(!replacement->isMinimized());
            QVERIFY(!replacement->close());
            QCOMPARE(closeRequests.size(), 2);
            manager.approveLightEditorClose(document.id);
            QTRY_VERIFY(replacement.isNull());
            manager.createAndShowLightEditorWindowWithRenderWindow(document, nullptr);
            replacement = activeLightEditor();
            QVERIFY(replacement);
        }
        QVERIFY(replacement.isNull());
    }
#endif

    void themeUpdatesExistingButtons() {
        UI::ToolButton button(UI::ButtonName::CloseWindow);
        button.resize(46, 42);
        button.setFocusPolicy(Qt::NoFocus);
        button.show();
        auto *style = QApplication::style();
        QVERIFY(dynamic_cast<UI::AppStyle *>(style));
        QCOMPARE(QApplication::font().family(), QStringLiteral("Inter"));
        for (auto variant : {UI::ThemeVariant::Light, UI::ThemeVariant::Dark}) {
            UI::AppTheme::applyTo(*qApp, variant);
            QCOMPARE(style, QApplication::style());
            const auto& colors = UI::AppTheme::palette(variant);
            QCOMPARE(&colors, &UI::AppTheme::currentPalette());
            QCOMPARE(QApplication::palette().color(QPalette::Button), colors.surface);
            QTRY_COMPARE(button.palette().color(QPalette::Button), colors.surface);
            for (auto name : {
#ifndef OURPAINT_WASM
                     UI::ButtonName::MinimizeWindow, UI::ButtonName::MaximizeWindow,
                     UI::ButtonName::RestoreWindow,
#endif
                     UI::ButtonName::CloseWindow}) {
                button.setButtonName(name);
                button.setAttribute(Qt::WA_UnderMouse, false);
                const QPixmap rendered = button.grab();
                const QImage actual = rendered.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
                const QPixmap icon = button.icon().pixmap(button.iconSize(), rendered.devicePixelRatio());
                QVERIFY(!icon.isNull());

                QImage expected(actual.size(), actual.format());
                expected.fill(actual.pixelColor(0, 0));
                QPainter painter(&expected);
                const auto iconRect = QStyle::alignedRect(button.layoutDirection(), Qt::AlignCenter,
                                                         icon.size(), actual.rect());
                painter.drawPixmap(iconRect, icon);
                painter.end();
                expected.setDevicePixelRatio(rendered.devicePixelRatio());
                if (variant == UI::ThemeVariant::Dark) {
                    const QRect sample = iconRect.adjusted(-2, -2, 2, 2);
                    QCOMPARE(actual.copy(sample), expected.copy(sample));
                } else {
                    QVERIFY(actual.copy(iconRect) != expected.copy(iconRect));
                    const auto center = actual.rect().center();
                    int darkest = 255;
                    for (int y = center.y() - 9; y <= center.y() + 9; ++y) {
                        for (int x = center.x() - 9; x <= center.x() + 9; ++x) {
                            darkest = qMin(darkest, actual.pixelColor(x, y).lightness());
                        }
                    }
                    QVERIFY(darkest < 150);
                }
            }
            button.setNativeHover(true);
            const auto hovered = button.grab().toImage();
            QCOMPARE(hovered.pixelColor(hovered.width() / 4, hovered.height() / 2), colors.danger);
            button.setDown(true);
            const auto pressed = button.grab().toImage();
            QCOMPARE(pressed.pixelColor(pressed.width() / 4, pressed.height() / 2), colors.dangerPressed);
            button.setDown(false);
            button.setNativeHover(false);
        }
    }

#ifdef OURPAINT_WASM
    void webStartsAndStaysInEditorWithoutAStartPage() {
        UI::MainWindow window;
        window.showEditor();
        auto *editor = window.centralWidget();
        QVERIFY(qobject_cast<UI::EditorPage *>(editor));
        QVERIFY(window.findChildren<QStackedWidget *>(QString(), Qt::FindDirectChildrenOnly).isEmpty());

        const auto *fileMenu = window.findChild<QMenu *>(UI::objectNameFor(UI::WidgetName::FileMenu));
        const auto *actions = window.findChild<UI::ActionSystem *>();
        QVERIFY(fileMenu && actions);
        for (const auto id : {UI::ActionId::OpenDocumentFile, UI::ActionId::CreateDocument}) {
            const auto *action = actions->action(id);
            QVERIFY(action && fileMenu->actions().contains(action));
            QVERIFY(!action->icon().isNull());
        }

        QSignalSpy active(&window, &UI::MainWindow::activeDocumentChanged);
        window.showDocument({7, {}, QStringLiteral("Drawing")});
        window.closeDocumentTab(7);
        QVERIFY(!active.isEmpty());
        QCOMPARE(active.last().first().toULongLong(), 0ULL);
        QCOMPARE(window.centralWidget(), editor);
        QVERIFY(editor->isVisible());
    }

    void webOpenForwardsBytesAndNeverForwardsALocalPath() {
        UI::UIManager manager;
        manager.showEditor();
        UI::MainWindow *window = nullptr;
        for (auto *widget : QApplication::topLevelWidgets()) {
            if (auto *main = qobject_cast<UI::MainWindow *>(widget); main && main->isVisible()) {
                window = main;
                break;
            }
        }
        QVERIFY(window);
        QSignalSpy opened(&manager, &UI::UIManager::documentFileOpenRequested);
        QSignalSpy actions(&manager, &UI::UIManager::actionRequested);
        window->dispatchAction({UI::ActionId::OpenDocumentFile, QStringLiteral("/local/Part.ourp")});
        QCOMPARE(actions.count(), 0);
        QCOMPARE(opened.count(), 0);

        const QString name = QStringLiteral("Part.ourp");
        const QByteArray bytes("a\0b", 3);
        window->acceptBrowserFile({}, bytes);
        window->acceptBrowserFile(QStringLiteral("not-a-project.txt"), bytes);
        QCOMPARE(opened.count(), 0);
        window->acceptBrowserFile(QStringLiteral("/ignored/") + name, bytes);
        QCOMPARE(opened.count(), 1);
        QCOMPARE(opened.first().at(0).toString(), name);
        QCOMPARE(opened.first().at(1).toByteArray(), bytes);
        QCOMPARE(actions.count(), 0);

        QSignalSpy scripts(&manager, &UI::UIManager::scriptFileOpenRequested);
        window->dispatchAction({UI::ActionId::OpenScriptFile, QStringLiteral("/local/Sketch.txt")});
        window->acceptBrowserScript({}, bytes);
        window->acceptBrowserScript(name, bytes);
        QCOMPARE(scripts.count(), 0);
        const QString scriptName = QStringLiteral("Sketch.TXT");
        window->acceptBrowserScript(QStringLiteral("/ignored/") + scriptName, bytes);
        QCOMPARE(scripts.count(), 1);
        QCOMPARE(scripts.first().at(0).toString(), scriptName);
        QCOMPARE(scripts.first().at(1).toByteArray(), bytes);
        QCOMPARE(opened.count(), 1);
        QCOMPARE(actions.count(), 0);
    }
#else
    void onlyLocalUrlsAreDropped() {
        UI::MainWindow window;
        window.showEditorPage();
        QSignalSpy dropped(&window, &UI::BaseWindow::projectFileDropped);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile project(directory.filePath(QStringLiteral("Project.OURP")));
        QVERIFY(project.open(QIODevice::WriteOnly));
        project.close();
        QMimeData data;
        auto urls = QList<QUrl>{QUrl(QStringLiteral("https://example.invalid/Project.ourp"))};
        data.setUrls(urls);
#if QT_VERSION >= QT_VERSION_CHECK(6, 12, 0)
        constexpr QPointF DROP_POSITION(20, 20);
#else
        constexpr QPoint DROP_POSITION(20, 20);
#endif
        QDragEnterEvent invalid(DROP_POSITION, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &invalid);
        QVERIFY(!invalid.isAccepted());
        const QUrl valid = QUrl::fromLocalFile(project.fileName());
        urls.append(valid);
        urls.append(valid);
        data.setUrls(urls);
        QDragEnterEvent enter(DROP_POSITION, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &enter);
        QVERIFY(enter.isAccepted());
        QDropEvent drop(DROP_POSITION, Qt::CopyAction, &data, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &drop);
        QVERIFY(drop.isAccepted());
        QCOMPARE(dropped.count(), 1);
        QCOMPARE(dropped.first().first().toString(), QFileInfo(project).canonicalFilePath());
    }
#endif
};

QTEST_MAIN(UiTests)
#include "UiTests.moc"
