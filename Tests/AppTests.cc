#include <DocumentHistory.h>
#include <DocumentPaths.h>
#include <SettingsStore.h>
#include <UIController.h>
#include <Render/ViewportWidget.h>

#include <Actions/ActionSystem.h>
#include <Appearance/AppTheme.h>
#include <Controls/ToolButton.h>
#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>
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
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>
#include <QToolButton>
#include <QUndoCommand>
#include <QtTest>

#include <iostream>
#include <thread>

namespace {
    class Increment final : public QUndoCommand {
    public:
        explicit Increment(int& value) : value_(value) {}
        void redo() override { ++value_; }
        void undo() override { --value_; }

    private:
        int& value_;
    };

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

    void documentStacksAreIndependent() {
        int first = 0;
        int second = 0;
        AppUI::DocumentHistory history;
        for (auto id : {1, 2}) {
            history.ensureDocument(id);
        }
        QVERIFY(!history.state(1).modified);
        QVERIFY(!history.pushCommand(3, std::make_unique<Increment>(first)));
        QVERIFY(!history.pushCommand(2, nullptr));
        QVERIFY(history.pushCommand(1, std::make_unique<Increment>(first)));
        QVERIFY(history.state(1).modified);
        QVERIFY(history.pushCommand(2, std::make_unique<Increment>(second)));
        history.undo(1);
        QCOMPARE(first, 0);
        QCOMPARE(second, 1);
        QVERIFY(!history.state(1).modified);
        QVERIFY(history.state(1).canRedo);
        QVERIFY(history.state(2).canUndo);
        history.ensureDocument(1);
        history.redo(1);
        QCOMPARE(first, 1);
        QVERIFY(history.state(1).modified);
        history.markClean(1);
        QVERIFY(!history.state(1).modified);
        history.removeDocument(1);
        history.undo(1);
        QCOMPARE(first, 1);
        QVERIFY(!history.state(1).canUndo);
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

    void controllerValidatesDocumentRequests() {
        AppUI::UIController controller;
        controller.start();
        auto *window = visibleWindow<UI::MainWindow>();
        QVERIFY(window);
        auto *tabs = window->findChild<UI::TabPanelWidget *>();
        QVERIFY(tabs);
        QVERIFY(!tabs->activeTab());
        QVERIFY(tabs->findChildren<UI::DocumentTabWidget *>().isEmpty());
        auto *startInput = window->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::DocumentNameInput));
        QVERIFY(startInput && startInput->isVisible());
        const auto invalidNames = {QStringLiteral("Name 2"), QStringLiteral("../a"), QString(201, 'x')};
        for (const auto& invalid : invalidNames) {
            window->dispatchAction({UI::ActionId::CreateDocument, invalid});
            QVERIFY(!tabs->activeTab());
            QVERIFY(tabs->findChildren<UI::DocumentTabWidget *>().isEmpty());
        }

        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{1});
        const qsizetype initialTabCount = tabs->findChildren<UI::DocumentTabWidget *>().size();
        QCOMPARE(initialTabCount, qsizetype{1});

        auto *addTab = tabs->findChild<QToolButton *>(UI::objectNameFor(UI::ButtonName::NewDocumentTab));
        QVERIFY(addTab);
        QTest::mouseClick(addTab, Qt::LeftButton);
        auto *draft = tabs->activeTab();
        QVERIFY(draft);
        QCOMPARE(draft->document().id, UI::DocumentID{});
        QCOMPARE(tabs->findChildren<UI::DocumentTabWidget *>().size(), initialTabCount + 1);
        auto *input = draft->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::RenameTabLineEdit));
        QVERIFY(input && input->isVisible());

        for (const auto& invalid : invalidNames) {
            input->setText(invalid);
            QTest::keyClick(input, Qt::Key_Return);
            QCOMPARE(tabs->activeTab(), draft);
            QCOMPARE(draft->document().id, UI::DocumentID{});
            QCOMPARE(tabs->findChildren<UI::DocumentTabWidget *>().size(), initialTabCount + 1);
            QVERIFY(input->isVisible());
            QCOMPARE(input->text(), invalid);
        }

        QFocusEvent focusOut(QEvent::FocusOut, Qt::TabFocusReason);
        QApplication::sendEvent(input, &focusOut);
        QCOMPARE(tabs->activeTab(), draft);
        QCOMPARE(draft->document().id, UI::DocumentID{});
        QVERIFY(input->isVisible());

        input->setText(QStringLiteral("  My project  "));
        QTest::keyClick(input, Qt::Key_Return);
        QCOMPARE(tabs->activeTab(), draft);
        QCOMPARE(draft->title(), QStringLiteral("My project"));
        const UI::DocumentID createdDocumentId = draft->document().id;
        QCOMPARE(createdDocumentId, UI::DocumentID{11});
        QCOMPARE(tabs->findChildren<UI::DocumentTabWidget *>().size(), initialTabCount + 1);
        QVERIFY(!input->isVisible());
        auto *tools = window->findChild<UI::ToolsWidget *>();
        QVERIFY(tools);
        auto *pointButton = tools->findChild<UI::ToolActionButton *>(
            UI::objectNameFor(UI::PrimitiveType::Point));
        auto *angleButton = tools->findChild<UI::ToolActionButton *>(
            UI::objectNameFor(UI::ConstraintType::Angle));
        QVERIFY(pointButton && angleButton);
        QSignalSpy toolChanges(&controller, &AppUI::UIController::activeToolChanged);
        QTest::mouseClick(pointButton, Qt::LeftButton);
        QCOMPARE(toolChanges.count(), 1);
        QVERIFY(pointButton->isChecked());
        controller.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Ellipse}}, true);
        auto *ellipseButton = tools->findChild<UI::ToolActionButton *>(
            UI::objectNameFor(UI::PrimitiveType::Ellipse));
        QVERIFY(ellipseButton && ellipseButton->isChecked());
        QVERIFY(!pointButton->isChecked());
        controller.setToolButtonsHighlighted({UI::SketchAction{UI::PrimitiveType::Ellipse}}, false);
        QVERIFY(!ellipseButton->isChecked());
        controller.setConstraintButtonsVisible({UI::ConstraintType::Angle}, false);
        QVERIFY(angleButton->isHidden());
        controller.setConstraintButtonsVisible({UI::ConstraintType::Angle}, true);
        QVERIFY(!angleButton->isHidden());
        QSignalSpy exports(&controller, &AppUI::UIController::documentExportRequested);
        window->dispatchAction({UI::ActionId::ExportPng, UI::DocumentID{createdDocumentId + 1}});
        window->dispatchAction({UI::ActionId::ExportPng, QStringLiteral("png")});
        QCOMPARE(exports.count(), 0);
        const auto verifyExport = [&window, &exports, createdDocumentId](const UI::ActionId action, const QString& extension) {
            window->dispatchAction({action, {}});
            QCOMPARE(exports.count(), 1);
            const auto args = exports.takeFirst();
            QCOMPARE(args[0].toULongLong(), static_cast<qulonglong>(createdDocumentId));
            QCOMPARE(args[1].toString(), extension);
        };
        verifyExport(UI::ActionId::ExportPng, QStringLiteral("png"));
        verifyExport(UI::ActionId::ExportJpg, QStringLiteral("jpg"));
        verifyExport(UI::ActionId::ExportPdf, QStringLiteral("pdf"));
        verifyExport(UI::ActionId::ExportSvg, QStringLiteral("svg"));
        verifyExport(UI::ActionId::ExportOurPaint, QStringLiteral("ourp"));
        QFile script(storage_.filePath(QStringLiteral("demo.txt")));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.close();
        QSignalSpy scripts(&controller, &AppUI::UIController::scriptFileOpenRequested);
        window->dispatchAction({UI::ActionId::OpenScriptFile, QStringLiteral("missing.txt")});
        window->dispatchAction({UI::ActionId::OpenDocumentFile, script.fileName()});
        QCOMPARE(tabs->activeTab()->document().id, createdDocumentId);
        QCOMPARE(scripts.count(), 0);
        window->dispatchAction({UI::ActionId::OpenScriptFile, script.fileName()});
        QCOMPARE(scripts.count(), 1);
        QCOMPARE(scripts.first()[0].toString(), QFileInfo(script).canonicalFilePath());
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
            int value = 0;
            AppUI::UIController controller;
            controller.start();
            auto *window = visibleWindow<UI::MainWindow>();
            QVERIFY(window);
            auto *tabs = window->findChild<UI::TabPanelWidget *>();
            QVERIFY(tabs);

            window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Tab close")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID tabDocumentId = tabs->activeTab()->document().id;
            auto *renderer = window->findChild<Render::ViewportWidget *>();
            QVERIFY(renderer);
            renderer->pointCreationRequested(Core::Point3{1.0, 2.0, 0.0});
            QVERIFY(controller.pushDocumentCommand(tabDocumentId, std::make_unique<Increment>(value)));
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
            QVERIFY(controller.pushDocumentCommand(lightDocumentId,
                                                   std::make_unique<Increment>(value)));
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
            QVERIFY(controller.pushDocumentCommand(
                firstApplicationDocumentId, std::make_unique<Increment>(value)));
            window->dispatchAction({UI::ActionId::CreateDocument,
                                    QStringLiteral("Application close second")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID secondApplicationDocumentId = tabs->activeTab()->document().id;
            QVERIFY(controller.pushDocumentCommand(
                secondApplicationDocumentId, std::make_unique<Increment>(value)));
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

    void controllerKeepsHistoryAcrossWindows() {
        int value = 0;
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
        QVERIFY(controller.pushDocumentCommand(1, std::make_unique<Increment>(value)));
        auto *actions = window->findChild<UI::ActionSystem *>();
        QVERIFY(actions);
        QCOMPARE(value, 1);
        QVERIFY(actions->action(UI::ActionId::Undo)->isEnabled());
        actions->action(UI::ActionId::Undo)->trigger();
        QCOMPARE(value, 0);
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
        auto *lightActions = light->findChild<UI::ActionSystem *>();
        QVERIFY(lightActions);
        QVERIFY(lightActions->action(UI::ActionId::Redo)->isEnabled());
        lightActions->action(UI::ActionId::Redo)->trigger();
        QCOMPARE(value, 1);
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
        QVERIFY(actions->action(UI::ActionId::Undo)->isEnabled());
        window->dispatchAction({UI::ActionId::CloseDocument, UI::DocumentID{1}});
        auto *unsaved = visibleWindow<UI::UnsavedChangesPanel>();
        QVERIFY(unsaved);
        auto *discard = unsaved->findChild<QPushButton *>(QStringLiteral("ui.dialog.discardChanges"));
        QVERIFY(discard);
        discard->click();
        QVERIFY(!tabs->activeTab());
        QVERIFY(!controller.pushDocumentCommand(1, std::make_unique<Increment>(value)));
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(!actions->action(UI::ActionId::Undo)->isEnabled());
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
