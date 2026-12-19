#include "../Lib/Appearance/Metrics.h"
#include "../Lib/Controls/WidgetName.h"
#include "../Lib/Pages/EditorPage.h"
#include "../Lib/Widgets/Editor/DocumentTabWidget.h"
#include "../Lib/Widgets/Editor/TabPanelWidget.h"
#include "../Lib/Widgets/NotificationToast.h"
#include "../Lib/Windows/MainWindow.h"

#include <QGuiApplication>
#include <QRegularExpression>
#include <QScreen>
#include <QTest>
#include <QWindow>

namespace {
    constexpr UI::DocumentID TEST_DOCUMENT_ID = 1;
}

class MainWindowTests final : public QObject {
    Q_OBJECT

private slots:
    void startPageIsVisibleOnLaunch();
    void editorShowsDocumentTab();
    void notificationFollowsOwnerScreen();
};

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

void MainWindowTests::editorShowsDocumentTab() {
    UI::MainWindow window;
    window.show();

    const UI::DocumentInfo document{
        TEST_DOCUMENT_ID,
        QStringLiteral("test.ourpaint"),
        QStringLiteral("Test drawing")
    };
    window.showDocument(document);

    auto *editorPage = window.findChild<UI::EditorPage *>(
        UI::objectNameFor(UI::WidgetName::EditorPage));
    QVERIFY(editorPage);
    QTRY_VERIFY(editorPage->isVisible());

    auto *tabsPanel = editorPage->findChild<UI::TabPanelWidget *>(
        UI::objectNameFor(UI::WidgetName::DocumentTabs));
    QVERIFY(tabsPanel);

    const auto tabs = tabsPanel->findChildren<UI::DocumentTabWidget *>();
    QCOMPARE(tabs.size(), 1);
    QCOMPARE(tabs.constFirst()->document().id, TEST_DOCUMENT_ID);
    QCOMPARE(tabs.constFirst()->title(), document.name);
    QVERIFY(tabs.constFirst()->isActive());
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
    const QSize expectedSize(UI::Metrics::NOTIFICATION_WIDTH, UI::Metrics::NOTIFICATION_MINIMUM_HEIGHT);
    const QPoint margin(UI::Metrics::NOTIFICATION_CORNER_MARGIN, UI::Metrics::NOTIFICATION_CORNER_MARGIN);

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

QTEST_MAIN(MainWindowTests)

#include "MainWindowTests.moc"
