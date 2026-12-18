#include "../Lib/Controls/WidgetName.h"
#include "../Lib/Pages/EditorPage.h"
#include "../Lib/Widgets/Editor/DocumentTabWidget.h"
#include "../Lib/Widgets/Editor/TabPanelWidget.h"
#include "../Lib/Windows/MainWindow.h"

#include <QTest>

namespace {
    constexpr UI::DocumentID TEST_DOCUMENT_ID = 1;
}

class MainWindowTests final : public QObject {
    Q_OBJECT

private slots:
    void startPageIsVisibleOnLaunch();
    void editorShowsDocumentTab();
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

QTEST_MAIN(MainWindowTests)

#include "MainWindowTests.moc"
