#include <Documents/DocumentPaths.h>
#include <Settings/SettingsStore.h>
#include <Application/UIController.h>
#include <Render/ViewportWidget.h>

#include <Actions/ActionSystem.h>
#include <Application/UIManager.h>
#include <Appearance/AppTheme.h>
#include <Controls/ToolButton.h>
#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>
#include <Localization/TranslationManager.h>
#include <Widgets/NotificationToast.h>
#include <Widgets/Editor/TabPanelWidget.h>
#include <Widgets/Editor/ToolsWidget.h>
#include <Widgets/Panels/DocumentConfirmationPanel.h>
#include <Widgets/Panels/ParameterInputPanel.h>
#include <Widgets/Panels/UnsavedChangesPanel.h>
#include <Widgets/Editor/DocumentTabWidget.h>
#include <Widgets/Start/DocumentFileWidget.h>
#include <Windows/MainWindow.h>
#include <Windows/LightEditorWindow.h>

#include <QApplication>
#include <QByteArray>
#include <QFileInfo>
#include <QFocusEvent>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QPointer>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>
#include <QToolButton>
#include <QtTest>

#include <iostream>
#include <thread>

namespace {
    template<class Window>
    Window *visibleWindow() {
        const auto windows = QApplication::topLevelWidgets();
        for (auto *widget : windows) {
            if (auto *window = qobject_cast<Window *>(widget); window && window->isVisible()) {
                return window;
            }
        }
        return nullptr;
    }

    class QuitOnLastWindowClosedGuard final {
    public:
        QuitOnLastWindowClosedGuard() : previous_(QApplication::quitOnLastWindowClosed()) {
            QApplication::setQuitOnLastWindowClosed(false);
        }

        ~QuitOnLastWindowClosedGuard() {
            QApplication::setQuitOnLastWindowClosed(previous_);
        }

    private:
        bool previous_{true};
    };

    constexpr UI::DocumentID SEED_DOCUMENT_ID{1};

    class DocumentFixture final {
        QuitOnLastWindowClosedGuard quitGuard_;

    public:
        DocumentFixture() {
            controller.start();
            window = visibleWindow<UI::MainWindow>();
            if (window) {
                tabs = window->findChild<UI::TabPanelWidget *>();
            }
        }

        bool selectSeedDocument() const {
            if (!tabs) {
                return false;
            }
            window->dispatchAction({UI::ActionId::SelectDocument, SEED_DOCUMENT_ID});
            const auto *active = tabs->activeTab();
            return active && active->document().id == SEED_DOCUMENT_ID;
        }

        UI::DocumentTabWidget *openDraft() const {
            if (!selectSeedDocument()) {
                return nullptr;
            }
            auto *add = tabs->findChild<QToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
            if (!add) {
                return nullptr;
            }
            QTest::mouseClick(add, Qt::LeftButton);
            auto *draft = tabs->activeTab();
            return draft && draft->document().id == UI::DocumentID{} ? draft : nullptr;
        }

        static QLineEdit *draftInput(UI::DocumentTabWidget *draft) {
            return draft ? draft->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::RenameTabLineEdit)) : nullptr;
        }

        AppUI::UIController controller;
        UI::MainWindow *window = nullptr;
        UI::TabPanelWidget *tabs = nullptr;
    };

    void invalidDocumentNames() {
        QTest::addColumn<QString>("name");
        QTest::newRow("contains a digit") << QStringLiteral("Name 2");
        QTest::newRow("traversal syntax") << QStringLiteral("../a");
        QTest::newRow("too long") << QString(201, 'x');
    }
}

class AppTests final : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        QVERIFY(storage_.isValid());
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, storage_.path());
        QStandardPaths::setTestModeEnabled(true);
        QApplication::setApplicationName(QStringLiteral("OurPaintTests"));
        UI::AppTheme::applyTo(*qApp);
    }

    void viewportRendersOnlyTheGrid() {
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
            QSKIP("Grid rendering requires a window-system OpenGL context");
        }
        Render::ViewportWidget viewport;
        viewport.setRenderColors(Qt::white, Qt::black);
        viewport.show();
        QTRY_VERIFY(viewport.isValid());
        const auto grid = viewport.grabFramebuffer();
        QVERIFY(!grid.isNull());
        QTest::mouseClick(&viewport, Qt::LeftButton);
        QCOMPARE(viewport.grabFramebuffer(), grid);

        viewport.setGrid(false, 1.0);
        const auto background = viewport.grabFramebuffer();
        QVERIFY(!background.isNull());
        QVERIFY(background != grid);
        QCOMPARE(background.pixelColor(background.rect().center()), QColor(Qt::white));

        viewport.setGrid(true, 1.0);
        QCOMPARE(viewport.grabFramebuffer(), grid);
    }

    void documentPathValidationStaysInApplicationLayer() {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());

        const QString target = directory.filePath(QStringLiteral("Test"));
        const QString destination = AppUI::DocumentPaths::projectDestination(target);
        QCOMPARE(destination, directory.filePath(QStringLiteral("Test.ourp")));
        QVERIFY(AppUI::DocumentPaths::isWritableProject(destination));
        QVERIFY(AppUI::DocumentPaths::projectDestination(QStringLiteral("relative.ourp")).isEmpty());
        QVERIFY(AppUI::DocumentPaths::projectDestination(
                    directory.filePath(QStringLiteral("wrong.txt"))).isEmpty());
        QVERIFY(AppUI::DocumentPaths::projectDestination(target + QChar::Null).isEmpty());
        QVERIFY(AppUI::DocumentPaths::readableProject(destination).isEmpty());

        QFile project(destination);
        QVERIFY(project.open(QIODevice::WriteOnly));
        project.close();
        QCOMPARE(AppUI::DocumentPaths::readableProject(destination),
                 QFileInfo(project).canonicalFilePath());
        QVERIFY(AppUI::DocumentPaths::readableScript(destination).isEmpty());
    }

    void settingsRoundTripAndValidation() {
        using namespace UI;
        const auto defaults = AppUI::SettingsStore::defaults();
        auto settings = defaults;
        AppUI::SettingsStore store;
        QVERIFY(!store.apply(settings, SettingsCategory::General, SettingsField::GridStep, 2.0));
        QVERIFY(!store.apply(settings, SettingsCategory::Snap, SettingsField::GridStep, QStringLiteral("nan")));
        QVERIFY(!store.apply(settings, SettingsCategory::Snap, SettingsField::GridStep, -1.0));
        QVERIFY(!store.apply(settings, SettingsCategory::General, SettingsField::Theme, 85));
        QVERIFY(!store.apply(settings, SettingsCategory::General, SettingsField::Theme, true));
        QVERIFY(!store.apply(settings, SettingsCategory::Snap, SettingsField::GridEnabled, QStringLiteral("true")));
        QVERIFY(!store.apply(settings, SettingsCategory::Snap, SettingsField::GridStep, true));
        QVERIFY(!store.apply(settings, SettingsCategory::General, SettingsField::DefaultProjectsDirectory,
                             QStringLiteral("relative")));
        QCOMPARE(settings, defaults);
        for (int i = 0; i <= static_cast<int>(SettingsField::TangentEnabled); ++i) {
            const auto field = static_cast<SettingsField>(i);
            const auto category = field <= SettingsField::Theme ? SettingsCategory::General : SettingsCategory::Snap;
            QVariant value;
            switch (field) {
            case SettingsField::DefaultScriptsDirectory:
            case SettingsField::DefaultProjectsDirectory:
                value = storage_.path();
                break;
            case SettingsField::Theme:
            case SettingsField::Solver:
            case SettingsField::Language:
                value = 2;
                break;
            case SettingsField::GridStep:
            case SettingsField::SnapStep:
                value = 3.5;
                break;
            default:
                value = !defaults.value(field).toBool();
                break;
            }
            QVERIFY(store.apply(settings, category, field, value));
            store.save(settings, field);
        }
        QVERIFY(store.sync());
        QCOMPARE(AppUI::SettingsStore().load(UiLanguage::English), settings);
        QSettings raw(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("OurPaint"), QStringLiteral("OurPaint"));
        QVERIFY(raw.fileName().startsWith(storage_.path()));
        raw.setValue(QStringLiteral("Snap/gridStep"), QStringLiteral("bad"));
        raw.setValue(QStringLiteral("General/theme"), 88);
        raw.sync();
        const auto restored = store.load(UiLanguage::English);
        QCOMPARE(restored.gridStep(), defaults.gridStep());
        QCOMPARE(restored.theme(), defaults.theme());
        QCOMPARE(restored.snapStep(), settings.snapStep());
        raw.clear();
        raw.sync();
    }

    void unifiedLogger() {
        QString path;
        const auto token = QUuid::createUuid().toString();
        {
            UI::ApplicationLogger logger;
            QVERIFY(logger.install());
            path = logger.logFilePath();
            UI::ApplicationLogger duplicate;
            QVERIFY(!duplicate.install());
            UI::assignObjectName(*this, QStringLiteral("test.logger"));
            UI::LogContextScope context(UI::LogCategory::Input, this);
            qInfo().noquote() << token;
            const QByteArray utf8 = token.toUtf8();
            std::cout.write(utf8.constData(), static_cast<std::streamsize>(utf8.size())) << std::endl;
            std::thread worker([token] {
                UI::ApplicationLogger::write(UI::LogLevel::Info, UI::LogCategory::General, nullptr, token);
            });
            worker.join();
            UI::ApplicationLogger::write(UI::LogLevel::Info, UI::LogCategory::Input, this,
                                         token + QStringLiteral("\nsecond line"));
        }
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadOnly));
        const auto log = file.readAll();
        QCOMPARE(log.count(token.toUtf8()), 4);
        QVERIFY(log.contains(token.toUtf8() + "\\nsecond line"));
        QVERIFY(!log.contains(path.toUtf8()));
        QVERIFY(log.contains("[stdout] [test.logger]"));
    }

    void closingLastDocumentDestroysMainRenderer() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        const auto renderers = test.window->findChildren<Render::ViewportWidget *>();
        QCOMPARE(renderers.size(), qsizetype{1});
        QPointer<Render::ViewportWidget> oldRenderer(renderers.front());

        test.window->dispatchAction({UI::ActionId::CloseDocument, SEED_DOCUMENT_ID});

        QVERIFY(!test.tabs->activeTab());
        QVERIFY(oldRenderer.isNull());
        QVERIFY(test.window->findChildren<Render::ViewportWidget *>().isEmpty());

        QVERIFY(test.selectSeedDocument());
        QCOMPARE(test.window->findChildren<Render::ViewportWidget *>().size(), qsizetype{1});
        QVERIFY(oldRenderer.isNull());
    }

    void replacingMainRendererDestroysOnlyThePreviousWidget() {
        UI::UIManager manager;
        QPointer<Render::ViewportWidget> previous(new Render::ViewportWidget);
        manager.setMainEditorRender(previous.data());

        QPointer<Render::ViewportWidget> replacement(new Render::ViewportWidget);
        manager.setMainEditorRender(replacement.data());

        QVERIFY(previous.isNull());
        QVERIFY(replacement);
        QVERIFY(replacement->parentWidget());

        manager.setMainEditorRender(replacement.data());
        QVERIFY(replacement);

        manager.clearMainEditorRender();
        QVERIFY(replacement.isNull());

        manager.clearMainEditorRender();
        QVERIFY(replacement.isNull());
    }

    void controllerStartsWithoutDocumentTab() {
        DocumentFixture test;
        QVERIFY(test.tabs);
        QVERIFY(!test.tabs->activeTab());
        QVERIFY(test.tabs->findChildren<UI::DocumentTabWidget *>().isEmpty());
        auto *input = test.window->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::DocumentNameInput));
        QVERIFY(input && input->isVisible());
    }

    void invalidStartPageNameDoesNotCreateDocument_data() {
        invalidDocumentNames();
    }

    void invalidStartPageNameDoesNotCreateDocument() {
        QFETCH(QString, name);
        DocumentFixture test;
        QVERIFY(test.tabs);
        test.window->dispatchAction({UI::ActionId::CreateDocument, name});
        QVERIFY(!test.tabs->activeTab());
        QVERIFY(test.tabs->findChildren<UI::DocumentTabWidget *>().isEmpty());
    }

    void selectingExistingDocumentOpensOneTab() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        QCOMPARE(test.tabs->findChildren<UI::DocumentTabWidget *>().size(), qsizetype{1});
    }

    void newTabOpensDraftNameEditor() {
        DocumentFixture test;
        auto *draft = test.openDraft();
        QVERIFY(draft);
        QCOMPARE(test.tabs->findChildren<UI::DocumentTabWidget *>().size(), qsizetype{2});
        auto *input = DocumentFixture::draftInput(draft);
        QVERIFY(input && input->isVisible());
    }

    void invalidDraftNameKeepsEditorOpen_data() {
        invalidDocumentNames();
    }

    void invalidDraftNameKeepsEditorOpen() {
        QFETCH(QString, name);
        DocumentFixture test;
        auto *draft = test.openDraft();
        auto *input = DocumentFixture::draftInput(draft);
        QVERIFY(input);
        input->setText(name);
        QTest::keyClick(input, Qt::Key_Return);
        QCOMPARE(test.tabs->activeTab(), draft);
        QCOMPARE(draft->document().id, UI::DocumentID{});
        QCOMPARE(test.tabs->findChildren<UI::DocumentTabWidget *>().size(), qsizetype{2});
        QVERIFY(input->isVisible());
        QCOMPARE(input->text(), name);
    }

    void leavingDraftEditorKeepsUnconfirmedTab() {
        DocumentFixture test;
        auto *draft = test.openDraft();
        auto *input = DocumentFixture::draftInput(draft);
        QVERIFY(input);
        input->setText(QStringLiteral("../a"));
        QTest::keyClick(input, Qt::Key_Return);
        QFocusEvent focusOut(QEvent::FocusOut, Qt::TabFocusReason);
        QApplication::sendEvent(input, &focusOut);
        QCOMPARE(test.tabs->activeTab(), draft);
        QCOMPARE(draft->document().id, UI::DocumentID{});
        QVERIFY(input->isVisible());
    }

    void validDraftNameCommitsTheSameTab() {
        DocumentFixture test;
        auto *draft = test.openDraft();
        auto *input = DocumentFixture::draftInput(draft);
        QVERIFY(input);
        input->setText(QStringLiteral("  My project  "));
        QTest::keyClick(input, Qt::Key_Return);
        QCOMPARE(test.tabs->activeTab(), draft);
        QCOMPARE(draft->title(), QStringLiteral("My project"));
        QCOMPARE(draft->document().id, UI::DocumentID{11});
        QCOMPARE(test.tabs->findChildren<UI::DocumentTabWidget *>().size(), qsizetype{2});
        QVERIFY(!input->isVisible());
    }

    void clickingPointToolActivatesItOnce() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        auto *point = test.window->findChild<UI::ToolActionButton *>(UI::objectNameFor(UI::PrimitiveType::Point));
        QVERIFY(point);
        QSignalSpy changes(&test.controller, &AppUI::UIController::activeToolChanged);
        QTest::mouseClick(point, Qt::LeftButton);
        QCOMPARE(changes.count(), 1);
        QVERIFY(point->isChecked());
    }

    void changingToolHighlightClearsPreviousHighlight() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        auto *point = test.window->findChild<UI::ToolActionButton *>(UI::objectNameFor(UI::PrimitiveType::Point));
        auto *ellipse = test.window->findChild<UI::ToolActionButton *>(UI::objectNameFor(UI::PrimitiveType::Ellipse));
        QVERIFY(point && ellipse);
        test.controller.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Point}}, true);
        QVERIFY(point->isChecked());
        test.controller.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Ellipse}}, true);
        QVERIFY(ellipse->isChecked());
        QVERIFY(!point->isChecked());
        test.controller.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Ellipse}}, false);
        QVERIFY(!ellipse->isChecked());
    }

    void constraintVisibilityCanBeChanged() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        auto *angle = test.window->findChild<UI::ToolActionButton *>(UI::objectNameFor(UI::ConstraintType::Angle));
        QVERIFY(angle);
        test.controller.setConstraintButtonsVisible({UI::ConstraintType::Angle}, false);
        QVERIFY(angle->isHidden());
        test.controller.setConstraintButtonsVisible({UI::ConstraintType::Angle}, true);
        QVERIFY(!angle->isHidden());
    }

    void invalidExportDoesNotEmitRequest() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        QSignalSpy exports(&test.controller, &AppUI::UIController::documentExportRequested);
        test.window->dispatchAction({UI::ActionId::ExportPng, UI::DocumentID{SEED_DOCUMENT_ID + 100}});
        test.window->dispatchAction({UI::ActionId::ExportPng, QStringLiteral("png")});
        QCOMPARE(exports.count(), 0);
    }

    void exportUsesActiveDocumentAndRequestedFormat_data() {
        QTest::addColumn<UI::ActionId>("action");
        QTest::addColumn<QString>("format");
        QTest::newRow("png") << UI::ActionId::ExportPng << QStringLiteral("png");
        QTest::newRow("jpg") << UI::ActionId::ExportJpg << QStringLiteral("jpg");
        QTest::newRow("pdf") << UI::ActionId::ExportPdf << QStringLiteral("pdf");
        QTest::newRow("svg") << UI::ActionId::ExportSvg << QStringLiteral("svg");
        QTest::newRow("ourp") << UI::ActionId::ExportOurPaint << QStringLiteral("ourp");
    }

    void exportUsesActiveDocumentAndRequestedFormat() {
        QFETCH(UI::ActionId, action);
        QFETCH(QString, format);
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        QSignalSpy exports(&test.controller, &AppUI::UIController::documentExportRequested);
        test.window->dispatchAction({action, {}});
        QCOMPARE(exports.count(), 1);
        const auto args = exports.takeFirst();
        QCOMPARE(args[0].toULongLong(), static_cast<qulonglong>(SEED_DOCUMENT_ID));
        QCOMPARE(args[1].toString(), format);
    }

    void incorrectOpenActionsLeaveActiveDocumentUnchanged() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile script(directory.filePath(QStringLiteral("demo.txt")));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.close();
        QSignalSpy scripts(&test.controller, &AppUI::UIController::scriptFileOpenRequested);
        test.window->dispatchAction({UI::ActionId::OpenScriptFile, directory.filePath(QStringLiteral("missing.txt"))});
        test.window->dispatchAction({UI::ActionId::OpenDocumentFile, script.fileName()});
        QVERIFY(test.tabs->activeTab());
        QCOMPARE(test.tabs->activeTab()->document().id, SEED_DOCUMENT_ID);
        QCOMPARE(scripts.count(), 0);
    }

    void openingScriptEmitsCanonicalPath() {
        DocumentFixture test;
        QVERIFY(test.selectSeedDocument());
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        QFile script(directory.filePath(QStringLiteral("demo.txt")));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.close();
        QSignalSpy scripts(&test.controller, &AppUI::UIController::scriptFileOpenRequested);
        test.window->dispatchAction({UI::ActionId::OpenScriptFile, script.fileName()});
        QCOMPARE(scripts.count(), 1);
        QCOMPARE(scripts.first()[0].toString(), QFileInfo(script).canonicalFilePath());
    }

    void demoUndoAndRedoOnlyShowNotifications() {
        AppUI::UIController controller;
        controller.start();
        auto *window = visibleWindow<UI::MainWindow>();
        QVERIFY(window);
        const auto notifications = [window](const bool enabled) {
            window->dispatchAction({
                UI::ActionId::UpdateSettings,
                UI::SettingsChangePayload{UI::SettingsCategory::General,
                                          UI::SettingsField::NotificationsEnabled, enabled}
            });
        };
        notifications(false);
        constexpr UI::DocumentID DOCUMENT = 1;
        window->dispatchAction({UI::ActionId::SelectDocument, DOCUMENT});
        auto *actions = window->findChild<UI::ActionSystem *>();
        QVERIFY(actions);

        for (const auto id : {UI::ActionId::Undo, UI::ActionId::Redo}) {
            notifications(true);
            auto *action = actions->action(id);
            QVERIFY(action && action->isEnabled());
            action->trigger();
            const UI::NotificationToast *toast = nullptr;
            for (const auto *candidate : window->findChildren<UI::NotificationToast *>()) {
                if (candidate->isVisible()) {
                    toast = candidate;
                    break;
                }
            }
            QVERIFY(toast);
            const auto *label = toast->findChild<QLabel *>();
            QVERIFY(label);
            const auto textId = id == UI::ActionId::Undo
                                    ? UI::TextId::EditorUndoTooltip
                                    : UI::TextId::EditorRedoTooltip;
            QCOMPARE(label->text(), UI::TranslationManager::translatedText(textId));
            notifications(false);
        }

        notifications(true);
        window->dispatchAction({UI::ActionId::CloseDocument, DOCUMENT});
        QVERIFY(!visibleWindow<UI::UnsavedChangesPanel>());
        auto *tabs = window->findChild<UI::TabPanelWidget *>();
        QVERIFY(tabs && !tabs->activeTab());
    }

    void saveAndParameterDialogsFollowDocument() {
        QPointer<UI::ParameterInputPanel> parameter;
        {
            AppUI::UIController controller;
            controller.start();
            auto *window = visibleWindow<UI::MainWindow>();
            QVERIFY(window);
            window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
            auto *actions = window->findChild<UI::ActionSystem *>();
            QVERIFY(actions);
            QSignalSpy saved(&controller, &AppUI::UIController::documentSaveRequested);
            auto *save = actions->action(UI::ActionId::SaveDocument);
            QVERIFY(save && save->isEnabled());
            save->trigger();
            QPointer<UI::DocumentConfirmationPanel> dialog = visibleWindow<UI::DocumentConfirmationPanel>();
            QVERIFY(dialog && dialog->parentWidget() == window);
            save->trigger();
            QCOMPARE(visibleWindow<UI::DocumentConfirmationPanel>(), dialog.data());
            auto *input = dialog->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::DocumentSavePathInput));
            QVERIFY(input);
            input->setText(QStringLiteral("relative.ourp"));
            QTest::keyClick(input, Qt::Key_Return);
            QPointer<UI::DocumentConfirmationPanel> invalidPathDialog =
                visibleWindow<UI::DocumentConfirmationPanel>();
            QVERIFY(invalidPathDialog && invalidPathDialog != dialog);
            QVERIFY(invalidPathDialog->isVisible());
            auto *error = invalidPathDialog->findChild<QLabel *>(
                UI::objectNameFor(UI::WidgetName::DocumentSavePathError));
            QVERIFY(error && error->isVisible());
            QCOMPARE(saved.count(), 0);
            QTest::keyClick(invalidPathDialog, Qt::Key_Escape);
            QTRY_VERIFY(invalidPathDialog.isNull());
            QTRY_VERIFY(dialog.isNull());
            QCOMPARE(saved.count(), 0);
            save->trigger();
            dialog = visibleWindow<UI::DocumentConfirmationPanel>();
            QVERIFY(dialog);
            input = dialog->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::DocumentSavePathInput));
            QVERIFY(input);
            const auto basePath = storage_.filePath(QStringLiteral("Example"));
            input->setText(basePath);
            QTest::keyClick(input, Qt::Key_Return);
            QCOMPARE(saved.count(), 1);
            QCOMPARE(saved.first()[0].toULongLong(), 1);
            QCOMPARE(saved.first()[1].toString(), basePath + QStringLiteral(".ourp"));
            QTRY_VERIFY(dialog.isNull());
            QVERIFY(controller.reportDocumentSaveResult(
                1, saved.first()[1].toString(), true));
            save->trigger();
            QCOMPARE(saved.count(), 2);
            QVERIFY(!visibleWindow<UI::DocumentConfirmationPanel>());
            QVERIFY(controller.reportDocumentSaveResult(
                1, saved.last()[1].toString(), true));
            QSignalSpy parameters(&controller, &AppUI::UIController::constraintParameterEntered);
            const UI::ActionRequest distance{UI::ActionId::ActivateSketchAction,
                                             UI::SketchAction{UI::ConstraintType::Distance}};
            window->dispatchAction(distance);
            parameter = visibleWindow<UI::ParameterInputPanel>();
            QVERIFY(parameter);
            input = parameter->findChild<QLineEdit *>();
            QVERIFY(input);
            input->setText(QStringLiteral("12,5"));
            QTest::keyClick(input, Qt::Key_Return);
            QCOMPARE(parameters.size(), 1);
            QCOMPARE(parameters.first()[0].toULongLong(), 1);
            QCOMPARE(parameters.first()[1].value<UI::ConstraintType>(), UI::ConstraintType::Distance);
            QCOMPARE(parameters.first()[2].toDouble(), 12.5);
            QTRY_VERIFY(parameter.isNull());
            window->dispatchAction(distance);
            parameter = visibleWindow<UI::ParameterInputPanel>();
            QVERIFY(parameter);
        }
        QVERIFY(parameter.isNull());
    }

    void closeRequestsRespectDirtyState() {
        const QuitOnLastWindowClosedGuard quitGuard;
        {
            AppUI::UIController controller;
            controller.start();
            auto *window = visibleWindow<UI::MainWindow>();
            QVERIFY(window);
            auto *tabs = window->findChild<UI::TabPanelWidget *>();
            QVERIFY(tabs);

            window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Tab close")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID tabDocumentId = tabs->activeTab()->document().id;
            QVERIFY(controller.markDocumentModified(tabDocumentId));
            window->dispatchAction({UI::ActionId::CloseDocument, tabDocumentId});
            auto *closePrompt = visibleWindow<UI::UnsavedChangesPanel>();
            QVERIFY(closePrompt);
            auto *cancel = closePrompt->findChild<QPushButton *>(QStringLiteral("ui.dialog.cancel"));
            QVERIFY(cancel);
            cancel->click();
            QTRY_VERIFY(!visibleWindow<UI::UnsavedChangesPanel>());
            QVERIFY(tabs->activeTab());

            window->dispatchAction({UI::ActionId::CloseDocument, tabDocumentId});
            closePrompt = visibleWindow<UI::UnsavedChangesPanel>();
            QVERIFY(closePrompt);
            auto *discard = closePrompt->findChild<QPushButton *>(
                QStringLiteral("ui.dialog.discardChanges"));
            QVERIFY(discard);
            discard->click();
            QTRY_VERIFY(!tabs->activeTab());

            window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Light close")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID lightDocumentId = tabs->activeTab()->document().id;
            QVERIFY(controller.markDocumentModified(lightDocumentId));
            tabs->detachDocumentTab(lightDocumentId);
            auto *light = visibleWindow<UI::LightEditorWindow>();
            QVERIFY(light);
            QSignalSpy saved(&controller, &AppUI::UIController::documentSaveRequested);
            light->close();
            auto *lightClosePrompt = visibleWindow<UI::UnsavedChangesPanel>();
            QVERIFY(lightClosePrompt);
            auto *saveChanges = lightClosePrompt->findChild<QPushButton *>(
                QStringLiteral("ui.dialog.saveChanges"));
            QVERIFY(saveChanges);
            saveChanges->click();
            auto *pathPanel = visibleWindow<UI::DocumentConfirmationPanel>();
            QVERIFY(pathPanel);
            auto *pathInput = pathPanel->findChild<QLineEdit *>(
                UI::objectNameFor(UI::WidgetName::DocumentSavePathInput));
            QVERIFY(pathInput);
            pathInput->setText(storage_.filePath(QStringLiteral("Light close")));
            QTest::keyClick(pathInput, Qt::Key_Return);
            QCOMPARE(saved.count(), 1);
            QVERIFY(visibleWindow<UI::LightEditorWindow>());
            QVERIFY(controller.reportDocumentSaveResult(
                lightDocumentId, saved.first()[1].toString(), true));
            QTRY_VERIFY(!visibleWindow<UI::LightEditorWindow>());

            window->dispatchAction({UI::ActionId::CreateDocument,
                                    QStringLiteral("Application close first")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID firstApplicationDocumentId = tabs->activeTab()->document().id;
            QVERIFY(controller.markDocumentModified(firstApplicationDocumentId));
            window->dispatchAction({UI::ActionId::CreateDocument,
                                    QStringLiteral("Application close second")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID secondApplicationDocumentId = tabs->activeTab()->document().id;
            QVERIFY(controller.markDocumentModified(secondApplicationDocumentId));
            window->close();
            auto *applicationClosePrompt = visibleWindow<UI::UnsavedChangesPanel>();
            QVERIFY(applicationClosePrompt);
            auto *cancelApplicationClose = applicationClosePrompt->findChild<QPushButton *>(
                QStringLiteral("ui.dialog.cancel"));
            QVERIFY(cancelApplicationClose);
            cancelApplicationClose->click();
            QVERIFY(window->isVisible());

            window->close();
            applicationClosePrompt = visibleWindow<UI::UnsavedChangesPanel>();
            QVERIFY(applicationClosePrompt);
            discard = applicationClosePrompt->findChild<QPushButton *>(
                QStringLiteral("ui.dialog.discardChanges"));
            QVERIFY(discard);
            discard->click();
            QTRY_VERIFY(visibleWindow<UI::UnsavedChangesPanel>());
            auto *discardNext = visibleWindow<UI::UnsavedChangesPanel>()->findChild<QPushButton *>(
                QStringLiteral("ui.dialog.discardChanges"));
            QVERIFY(discardNext);
            discardNext->click();
            QTRY_VERIFY(!window->isVisible());
        }
    }

    void controllerKeepsDocumentStateAcrossWindows() {
        AppUI::UIController controller;
        controller.start();
        auto *window = visibleWindow<UI::MainWindow>();
        QVERIFY(window);
        QCOMPARE(window->findChildren<UI::DocumentFileWidget *>().size(), 10);
        auto *tabs = window->findChild<UI::TabPanelWidget *>();
        QVERIFY(tabs);
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{999}});
        QVERIFY(!tabs->activeTab());
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, 1);
        verifyEditorFrame(window);
        window->dispatchAction({UI::ActionId::RenameDocument, UI::DocumentRenamePayload{1, QStringLiteral("name 2")}});
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("name 1"));
        window->dispatchAction({UI::ActionId::RenameDocument, UI::DocumentRenamePayload{1, QStringLiteral("Part")}});
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("Part"));
        QVERIFY(controller.markDocumentModified(1));
        controller.setDofValue(1, 23);
        tabs->detachDocumentTab(1);
        auto *light = visibleWindow<UI::LightEditorWindow>();
        QVERIFY(light);
        verifyEditorFrame(light);
        auto *dof = light->findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::DofValue));
        QVERIFY(dof);
        QCOMPARE(dof->text(), QStringLiteral("23"));
        controller.setDofValue(1, 42);
        QCOMPARE(dof->text(), QStringLiteral("42"));
        auto *home = light->findChild<QToolButton *>(UI::objectNameFor(UI::ButtonName::LightEditorHome));
        QVERIFY(home);
        home->click();
        QVERIFY(!visibleWindow<UI::LightEditorWindow>());
        verifyEditorFrame(window);
        dof = window->findChild<QLabel *>(UI::objectNameFor(UI::WidgetName::DofValue));
        QVERIFY(dof);
        QCOMPARE(dof->text(), QStringLiteral("42"));
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, 1);
        window->dispatchAction({UI::ActionId::CloseDocument, UI::DocumentID{1}});
        auto *unsaved = visibleWindow<UI::UnsavedChangesPanel>();
        QVERIFY(unsaved);
        auto *discard = unsaved->findChild<QPushButton *>(QStringLiteral("ui.dialog.discardChanges"));
        QVERIFY(discard);
        discard->click();
        QVERIFY(!tabs->activeTab());
        QVERIFY(!controller.markDocumentModified(1));
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        window->dispatchAction({UI::ActionId::CloseDocument, UI::DocumentID{1}});
        QVERIFY(!visibleWindow<UI::UnsavedChangesPanel>());
        QVERIFY(!tabs->activeTab());
        window->dispatchAction({UI::ActionId::DeleteDocument, UI::DocumentID{1}});
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(!tabs->activeTab());
    }

private:
    static void verifyEditorFrame(QWidget *window) {
        const auto renderers = window->findChildren<Render::ViewportWidget *>();
        QCOMPARE(renderers.size(), 1);
        QPointer<Render::ViewportWidget> render = renderers.front();
        QVERIFY(render);
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
            return;
        }
        QTRY_VERIFY_WITH_TIMEOUT(render && render->isValid(), 4000);
        const auto frame = render->grabFramebuffer();
        QVERIFY(!frame.isNull());
        QVERIFY(frame.width() > 0 && frame.height() > 0);
    }

    QTemporaryDir storage_;
};

QTEST_MAIN(AppTests)
#include "AppTests.moc"
