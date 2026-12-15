#include <Documents/DocumentPaths.h>
#include <Settings/SettingsStore.h>
#include <Application/UIController.h>
#include <Render/ViewportWindow.h>

#include <Actions/ActionSystem.h>
#include <Appearance/AppTheme.h>
#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>
#include <Widgets/Editor/TabPanelWidget.h>
#include <Widgets/PainterWidget.h>
#include <Widgets/Editor/ToolsWidget.h>
#include <Widgets/Panels/DocumentConfirmationPanel.h>
#include <Widgets/Panels/ParameterInputPanel.h>
#include <Widgets/Panels/UnsavedChangesPanel.h>
#include <Widgets/Editor/DocumentTabWidget.h>
#include <Widgets/Start/DocumentFileWidget.h>
#include <Windows/MainWindow.h>
#include <Windows/LightEditorWindow.h>

#include <QApplication>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QScreen>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUuid>
#include <QToolButton>
#include <QtTest>

#include <iostream>
#include <thread>

#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
#ifdef Q_OS_WIN
    QRect screenRect(const RECT& bounds) {
        return {bounds.left, bounds.top, bounds.right - bounds.left, bounds.bottom - bounds.top};
    }

    QRect clientAreaOnScreen(HWND hwnd) {
        RECT area{};
        POINT origin{};
        if (!GetClientRect(hwnd, &area) || !ClientToScreen(hwnd, &origin)) {
            return {};
        }
        return {origin.x, origin.y, area.right, area.bottom};
    }
#endif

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

    QList<AppUI::Render::ViewportWindow *> renderWindows(QWidget *widget) {
        QList<AppUI::Render::ViewportWindow *> renderers;
        const auto *owner = widget->windowHandle();
        if (!owner) {
            return renderers;
        }
        for (auto *window : QGuiApplication::allWindows()) {
            auto *renderer = qobject_cast<AppUI::Render::ViewportWindow *>(window);
            if (renderer && owner->isAncestorOf(renderer, QWindow::ExcludeTransients)) {
                renderers.append(renderer);
            }
        }
        return renderers;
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

#ifdef Q_OS_WIN
    void nativeResizeKeepsOppositeEdgesFixed_data() {
        if (QGuiApplication::platformName() != QStringLiteral("windows")) {
            QSKIP("Requires the native Windows platform plugin.");
        }
        QTest::addColumn<QRect>("workArea");
        const auto screens = QGuiApplication::screens();
        for (qsizetype i = 0; i < screens.size(); ++i) {
            const auto *screen = screens.at(i);
            QVERIFY(screen);
            const auto name = QStringLiteral("screen-%1-scale-%2").arg(i).arg(screen->devicePixelRatio());
            QTest::newRow(qPrintable(name)) << screen->availableGeometry();
        }
    }

    void nativeResizeKeepsOppositeEdgesFixed() {
        QFETCH(QRect, workArea);
        UI::MainWindow window;
        window.move(workArea.center() - window.rect().center());
        const QSize requested = window.size();
        window.show();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(window.size(), requested);

        auto *renderer = new AppUI::Render::ViewportWindow;
        window.setMainEditorWindowRender(renderer);
        window.showDocument({1, {}, QStringLiteral("Resize")});
        verifyEditorFrame(&window);
        QCoreApplication::processEvents();
        QCOMPARE(window.size(), requested);

        const auto hwnd = reinterpret_cast<HWND>(window.winId());
        RECT frame{};
        QVERIFY(GetWindowRect(hwnd, &frame));
        const QRect client = clientAreaOnScreen(hwnd);
        QVERIFY(client.isValid());
        QCOMPARE(client.top(), frame.top);
        QVERIFY(client.left() > frame.left);
        QVERIFY(client.right() + 1 < frame.right);
        QVERIFY(client.bottom() + 1 < frame.bottom);

        const auto hit = [hwnd](LONG x, LONG y) {
            return SendMessage(hwnd, WM_NCHITTEST, 0, MAKELPARAM(x, y));
        };
        QCOMPARE(hit(frame.left, client.center().y()), HTLEFT);
        QCOMPARE(hit(client.center().x(), frame.top), HTTOP);
        QCOMPARE(hit(frame.left, frame.top), HTTOPLEFT);
        QCOMPARE(hit(frame.right - 1, client.center().y()), HTRIGHT);
        QCOMPARE(hit(client.center().x(), frame.bottom - 1), HTBOTTOM);

        constexpr qint32 STEP = 16;
        for (const QPoint offset : {QPoint(STEP, 0), QPoint(), QPoint(0, STEP), QPoint(),
                                    QPoint(1, 1), QPoint(STEP, STEP), QPoint()}) {
            const LONG left = frame.left + offset.x();
            const LONG top = frame.top + offset.y();
            QVERIFY(SetWindowPos(hwnd, nullptr, left, top, frame.right - left, frame.bottom - top,
                                 SWP_NOZORDER | SWP_NOACTIVATE));
            QCoreApplication::processEvents();
            const QRect expected = client.adjusted(offset.x(), offset.y(), 0, 0);
            QCOMPARE(clientAreaOnScreen(hwnd), expected);
            QCOMPARE(window.size(), expected.size() / window.devicePixelRatioF());
        }
        QCOMPARE(window.size(), requested);

        MONITORINFO screen{};
        screen.cbSize = sizeof(screen);
        QVERIFY(GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &screen));
        window.showMaximized();
        QTRY_COMPARE(clientAreaOnScreen(hwnd), screenRect(screen.rcWork));
        window.showNormal();
        QTRY_COMPARE(clientAreaOnScreen(hwnd), client);
        window.showFullScreen();
        QTRY_COMPARE(clientAreaOnScreen(hwnd), screenRect(screen.rcMonitor));
        window.showNormal();
        QTRY_COMPARE(clientAreaOnScreen(hwnd), client);
    }
#endif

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
            std::cout << token.toStdString() << std::endl;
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
        auto *input = window->findChild<QLineEdit *>(UI::objectNameFor(UI::WidgetName::DocumentNameInput));
        QVERIFY(tabs && input);
        window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Sketch")});
        auto *sketchTab = tabs->activeTab();
        QVERIFY(sketchTab);
        QCOMPARE(sketchTab->title(), QStringLiteral("Sketch"));
        QCOMPARE(sketchTab->document().id, UI::DocumentID{11});
        for (const auto& invalid : {QStringLiteral("Name 2"), QStringLiteral("../a"), QString(201, 'x')}) {
            window->dispatchAction({UI::ActionId::CreateDocument, invalid});
            QCOMPARE(tabs->activeTab(), sketchTab);
        }
        input->setText(QStringLiteral("  My project  "));
        QTest::keyClick(input, Qt::Key_Return);
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("My project"));
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{12});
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
        window->dispatchAction({UI::ActionId::ExportPng, UI::DocumentID{999}});
        window->dispatchAction({UI::ActionId::ExportPng, QStringLiteral("png")});
        QCOMPARE(exports.count(), 0);
        const auto verifyExport = [&window, &exports](const UI::ActionId action, const QString& extension) {
            window->dispatchAction({action, {}});
            QCOMPARE(exports.count(), 1);
            const auto args = exports.takeFirst();
            QCOMPARE(args[0].toULongLong(), 12);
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
        QCOMPARE(tabs->activeTab()->document().id, 12);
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
            AppUI::UIController controller;
            controller.start();
            auto *window = visibleWindow<UI::MainWindow>();
            QVERIFY(window);
            auto *tabs = window->findChild<UI::TabPanelWidget *>();
            QVERIFY(tabs);

            window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Sketch")});
            window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Tab close")});
            QVERIFY(tabs->activeTab());
            const UI::DocumentID tabDocumentId = tabs->activeTab()->document().id;
            QVERIFY(!renderWindows(window).isEmpty());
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
            QTRY_VERIFY(tabs->activeTab() && tabs->activeTab()->document().id == UI::DocumentID{11});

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

    void nativeGridUpdatesAndRecreatesSurface() {
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
            QSKIP("Requires a native OpenGL surface.");
        }
        constexpr qint32 FRAME_TIMEOUT_MS = 4000;
        constexpr qint32 TEST_WIDTH = 480;
        constexpr qint32 TEST_HEIGHT = 320;
        const QColor background(QStringLiteral("#182430"));
        const QColor grid(QStringLiteral("#C8D2DC"));
        AppUI::Render::ViewportWindow render;
        QSignalSpy frames(&render, &AppUI::Render::ViewportWindow::frameRendered);
        QSignalSpy failures(&render, &AppUI::Render::ViewportWindow::renderFailed);
        render.resize(TEST_WIDTH, TEST_HEIGHT);
        render.setRenderColors(background, grid);
        render.show();
        QVERIFY(QTest::qWaitForWindowExposed(&render));
        QTRY_VERIFY_WITH_TIMEOUT(!frames.isEmpty() || !failures.isEmpty(), FRAME_TIMEOUT_MS);
        QVERIFY(failures.isEmpty());
        QVERIFY(render.screen());
        const auto capture = [&render]() {
            return render.screen()->grabWindow(render.winId()).toImage();
        };
        const auto backgroundPixels = [&background](const QImage& image) {
            qsizetype count = 0;
            for (qint32 y = 0; y < image.height(); ++y) {
                for (qint32 x = 0; x < image.width(); ++x) {
                    if (image.pixelColor(x, y).rgb() == background.rgb()) {
                        ++count;
                    }
                }
            }
            return count;
        };
        const QImage gridFrame = capture();
        QVERIFY(!gridFrame.isNull());
        const qsizetype totalPixels = gridFrame.width() * gridFrame.height();
        const qsizetype gridBackgroundPixels = backgroundPixels(gridFrame);
        QVERIFY(gridBackgroundPixels > totalPixels / 2);
        QVERIFY(gridBackgroundPixels < totalPixels);

        frames.clear();
        render.setGrid(false, 1.0);
        QTRY_VERIFY_WITH_TIMEOUT(!frames.isEmpty(), FRAME_TIMEOUT_MS);
        QTRY_COMPARE_WITH_TIMEOUT(backgroundPixels(capture()), totalPixels, FRAME_TIMEOUT_MS);

        frames.clear();
        render.setGrid(true, 2.0);
        QTRY_VERIFY_WITH_TIMEOUT(!frames.isEmpty(), FRAME_TIMEOUT_MS);
        QTRY_VERIFY_WITH_TIMEOUT(backgroundPixels(capture()) < totalPixels, FRAME_TIMEOUT_MS);

        render.destroy();
        frames.clear();
        render.resize(TEST_HEIGHT, TEST_WIDTH);
        render.show();
        QVERIFY(QTest::qWaitForWindowExposed(&render));
        QTRY_VERIFY_WITH_TIMEOUT(!frames.isEmpty() || !failures.isEmpty(), FRAME_TIMEOUT_MS);
        QVERIFY(failures.isEmpty());
        render.requestUpdate();
        // Destruction must join the worker even with a frame pending.
    }

    void documentsMoveBetweenEditorWindows() {
        AppUI::UIController controller;
        controller.start();
        auto *window = visibleWindow<UI::MainWindow>();
        QVERIFY(window);
        QCOMPARE(window->findChildren<UI::DocumentFileWidget *>().size(), 10);
        window->dispatchAction({UI::ActionId::CreateDocument, QStringLiteral("Sketch")});
        auto *tabs = window->findChild<UI::TabPanelWidget *>();
        QVERIFY(tabs);
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("Sketch"));
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{11});
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{999}});
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{11});
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, 1);
        verifyEditorFrame(window);
        window->dispatchAction({UI::ActionId::RenameDocument, UI::DocumentRenamePayload{1, QStringLiteral("name 2")}});
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("name 1"));
        window->dispatchAction({UI::ActionId::RenameDocument, UI::DocumentRenamePayload{1, QStringLiteral("Part")}});
        QCOMPARE(tabs->activeTab()->title(), QStringLiteral("Part"));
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
        QVERIFY(controller.markDocumentModified(1));
        window->dispatchAction({UI::ActionId::CloseDocument, UI::DocumentID{1}});
        auto *unsaved = visibleWindow<UI::UnsavedChangesPanel>();
        QVERIFY(unsaved);
        auto *discard = unsaved->findChild<QPushButton *>(QStringLiteral("ui.dialog.discardChanges"));
        QVERIFY(discard);
        discard->click();
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{11});
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{1});
        window->dispatchAction({UI::ActionId::DeleteDocument, UI::DocumentID{1}});
        window->dispatchAction({UI::ActionId::SelectDocument, UI::DocumentID{1}});
        QVERIFY(tabs->activeTab());
        QCOMPARE(tabs->activeTab()->document().id, UI::DocumentID{11});
    }

private:
    static void verifyEditorFrame(QWidget *window) {
        const auto renderers = renderWindows(window);
        QCOMPARE(renderers.size(), 1);
        QPointer<AppUI::Render::ViewportWindow> render = renderers.front();
        QVERIFY(render);
        if (QGuiApplication::platformName() == QStringLiteral("offscreen")) {
            return;
        }
        QSignalSpy frames(render, &AppUI::Render::ViewportWindow::frameRendered);
        QSignalSpy failures(render, &AppUI::Render::ViewportWindow::renderFailed);
        QTRY_VERIFY_WITH_TIMEOUT(render && render->isExposed(), 4000);
        render->requestUpdate();
        QTRY_VERIFY_WITH_TIMEOUT(!frames.isEmpty() || !failures.isEmpty(), 4000);
        QVERIFY2(failures.isEmpty(), "Native OpenGL rendering failed.");
        QVERIFY(render->screen());
        const auto frame = render->screen()->grabWindow(render->winId());
        QVERIFY(!frame.isNull());
        QVERIFY(frame.width() > 0 && frame.height() > 0);
    }

    QTemporaryDir storage_;
};

QTEST_MAIN(AppTests)
#include "AppTests.moc"
