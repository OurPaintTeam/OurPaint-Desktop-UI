#include <Application/UIManager.h>

#include <QApplication>
#include <QSignalSpy>
#include <QWidget>
#include <QtTest>

#include <algorithm>

class UiStartupTests final : public QObject {
    Q_OBJECT

private slots:
    void opensStartPageAndEditor() {
        UI::UIManager ui;
        const QSignalSpy startPageShown(&ui, &UI::UIManager::startPageShown);

        ui.showStartPage();
        QCOMPARE(startPageShown.count(), 1);
        const auto windows = QApplication::topLevelWidgets();
        QVERIFY(std::any_of(windows.cbegin(), windows.cend(), [](const QWidget *window) {
            return window->isVisible();
        }));

        const UI::DocumentInfo document{1, {}, QStringLiteral("Startup test")};
        ui.showDocument(document);
        QVERIFY(ui.activateDocumentTab(document.id));
        QTRY_VERIFY(ui.isNotificationPresentationReady());
    }
};

QTEST_MAIN(UiStartupTests)
#include "UiStartupTests.moc"
