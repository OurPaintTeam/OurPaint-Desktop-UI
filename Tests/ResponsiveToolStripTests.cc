#include <QEvent>
#include <QHBoxLayout>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSignalSpy>
#include <QTest>
#include <QWidget>
#include <functional>

#include "../Lib/Controls/ToolButton.h"
#include "../Lib/Controls/WidgetName.h"
#include "../Lib/Widgets/ResponsiveToolStrip.h"
#include "../Lib/Widgets/ResponsiveToolStripLayout.h"
#include "../Lib/Widgets/ToolOverflowPanel.h"

namespace {
constexpr int BUTTON_SIZE = 32;
constexpr int PINNED_WIDTH = 30;
constexpr int TOOL_WIDTH = 20;
constexpr int SEPARATOR_WIDTH = 1;
constexpr int TOOL_SPACING = 2;

class ParentChangeObserver final : public QObject {
public:
    std::function<void()> changed;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override {
        if (event->type() == QEvent::ParentChange && changed) {
            changed();
        }
        return QObject::eventFilter(watched, event);
    }
};

QVector<UI::Detail::ToolStripLayoutItem> toolbarModel() {
    return {
        {PINNED_WIDTH, false, false, true},   {SEPARATOR_WIDTH, false, true, true}, {TOOL_WIDTH, true, false, true}, {TOOL_WIDTH, true, false, true},
        {SEPARATOR_WIDTH, false, true, true}, {TOOL_WIDTH, true, false, true},      {TOOL_WIDTH, true, false, true},
    };
}

QString visibilityMask(const QBitArray& bits) {
    QString text;
    for (qsizetype index = 0; index < bits.size(); ++index) {
        text.append(bits.testBit(index) ? QLatin1Char('1') : QLatin1Char('0'));
    }
    return text;
}

QStringList popupOrder(const UI::ToolOverflowPanel& panel) {
    QStringList names;
    const auto* layout = panel.contentLayout();
    const QString separatorName = UI::objectNameFor(UI::WidgetName::ResponsiveToolStripSeparator);
    for (int index = 0; index < layout->count(); ++index) {
        const QWidget* widget = layout->itemAt(index)->widget();
        if (widget) {
            names.append(widget->objectName() == separatorName ? QStringLiteral("|") : widget->objectName());
        }
    }
    return names;
}
}  // namespace

class ResponsiveToolStripTests final : public QObject {
    Q_OBJECT

private slots:
    void firstFittingWidth_data();
    void firstFittingWidth();
    void thresholdsMatchFullScan();
    void availabilityChangesPlan();
    void popupRestoresWidgetsAfterResize();
    void popupAbortsWhenReparentingChangesAvailability();
};

void ResponsiveToolStripTests::firstFittingWidth_data() {
    QTest::addColumn<int>("width");
    QTest::addColumn<int>("overflowCount");
    QTest::addColumn<QString>("expectedVisibility");
    QTest::newRow("below full width") << 123 << 2 << QStringLiteral("1111000");
    QTest::newRow("full width") << 124 << 0 << QStringLiteral("1111111");
    QTest::newRow("above full width") << 125 << 0 << QStringLiteral("1111111");
    QTest::newRow("below next threshold") << 110 << 3 << QStringLiteral("1110000");
    QTest::newRow("next threshold") << 111 << 2 << QStringLiteral("1111000");
    QTest::newRow("above next threshold") << 112 << 2 << QStringLiteral("1111000");
    QTest::newRow("below minimum possible width") << 63 << 4 << QStringLiteral("1000000");
}

void ResponsiveToolStripTests::firstFittingWidth() {
    QFETCH(int, width);
    QFETCH(int, overflowCount);
    QFETCH(QString, expectedVisibility);
    const UI::Detail::ResponsiveToolStripLayout layout(toolbarModel(), TOOL_SPACING, BUTTON_SIZE);
    const auto count = layout.overflowCountForWidth(width);
    QCOMPARE(count, overflowCount);
    const auto plan = layout.planForOverflowCount(count);
    QCOMPARE(visibilityMask(plan.mainVisibility), expectedVisibility);
    QCOMPARE(plan.overflowItems.size(), overflowCount);
}

void ResponsiveToolStripTests::thresholdsMatchFullScan() {
    QRandomGenerator random(0x4154);
    for (int round = 0; round < 300; ++round) {
        QVector<UI::Detail::ToolStripLayoutItem> items;
        const int length = random.bounded(32);
        for (int i = 0; i < length; ++i) {
            items.append(UI::Detail::ToolStripLayoutItem{random.bounded(1, 45), random.bounded(3) != 0, random.bounded(4) == 0, random.bounded(5) != 0});
        }
        const int spacing = random.bounded(8);
        const int button = random.bounded(1, 64);
        const UI::Detail::ResponsiveToolStripLayout layout(items, spacing, button);
        const auto total =
            std::count_if(items.begin(), items.end(), [](const auto& entry) { return entry.available && entry.canOverflow && !entry.separator; });
        QVector<int> widths;
        for (int n = 0; n <= total; ++n) {
            const auto plan = layout.planForOverflowCount(n);
            int width = n ? button : 0;
            int count = n ? 1 : 0;
            for (int i = 0; i < length; ++i) {
                if (plan.mainVisibility.testBit(i)) {
                    QVERIFY(items.at(i).available);
                    width += items.at(i).width;
                    ++count;
                }
            }
            widths.append(width + qMax(0, count - 1) * spacing);
        }
        for (const int threshold : widths) {
            for (int delta : {-1, 0, 1}) {
                const int width = threshold + delta;
                int expected = 0;
                while (expected < total && widths.at(expected) > width) {
                    ++expected;
                }
                QCOMPARE(layout.overflowCountForWidth(width), expected);
            }
        }
    }
}

void ResponsiveToolStripTests::availabilityChangesPlan() {
    auto items = toolbarModel();
    const UI::Detail::ResponsiveToolStripLayout all(items, TOOL_SPACING, BUTTON_SIZE);
    QCOMPARE(all.overflowCountForWidth(90), 3);

    items[2].available = false;
    const UI::Detail::ResponsiveToolStripLayout withoutFirstTool(items, TOOL_SPACING, BUTTON_SIZE);
    QCOMPARE(withoutFirstTool.overflowCountForWidth(90), 2);
    const auto plan = withoutFirstTool.planForOverflowCount(2);
    QCOMPARE(visibilityMask(plan.mainVisibility), QStringLiteral("1101000"));
    QCOMPARE(plan.overflowItems.at(0).index, 5);
    QCOMPARE(plan.overflowItems.at(1).index, 6);
    QVERIFY(!plan.overflowItems.at(0).separatorBefore && !plan.overflowItems.at(1).separatorBefore);
    QCOMPARE(plan.overflowContentWidth({TOOL_WIDTH, TOOL_WIDTH}, TOOL_SPACING, SEPARATOR_WIDTH), 2 * TOOL_WIDTH + TOOL_SPACING);

    // A divider needs an available control on both sides.
    const UI::Detail::ResponsiveToolStripLayout unavailableRight(
        {{TOOL_WIDTH, false, false, true}, {SEPARATOR_WIDTH, false, true, true}, {TOOL_WIDTH, true, false, false}}, TOOL_SPACING, BUTTON_SIZE);
    QCOMPARE(visibilityMask(unavailableRight.planForOverflowCount(0).mainVisibility), QStringLiteral("100"));
    const UI::Detail::ResponsiveToolStripLayout unavailableLeft(
        {{TOOL_WIDTH, false, false, false}, {SEPARATOR_WIDTH, false, true, true}, {TOOL_WIDTH, true, false, true}}, TOOL_SPACING, BUTTON_SIZE);
    QCOMPARE(visibilityMask(unavailableLeft.planForOverflowCount(0).mainVisibility), QStringLiteral("001"));
}

void ResponsiveToolStripTests::popupRestoresWidgetsAfterResize() {
    QWidget root;
    root.resize(300, 120);
    UI::ResponsiveToolStrip strip(BUTTON_SIZE, BUTTON_SIZE, &root);
    strip.resize(88, BUTTON_SIZE);
    const auto addButton = [&](const QString& name, const int width, const bool canOverflow = true) {
        auto* button = new QPushButton(name, &strip);
        button->setObjectName(name);
        button->setFixedSize(width, BUTTON_SIZE);
        strip.addItem(button, canOverflow);
        return button;
    };
    auto* pinned = addButton(QStringLiteral("pinned"), PINNED_WIDTH, false);
    strip.addSeparator(BUTTON_SIZE);
    auto* first = addButton(QStringLiteral("first"), TOOL_WIDTH);
    auto* second = addButton(QStringLiteral("second"), TOOL_WIDTH);
    strip.addSeparator(BUTTON_SIZE);
    auto* third = addButton(QStringLiteral("third"), TOOL_WIDTH);
    auto* fourth = addButton(QStringLiteral("fourth"), TOOL_WIDTH);
    QSignalSpy activations(second, &QPushButton::clicked);

    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    auto* overflow = strip.findChild<UI::ToolButton*>(UI::objectNameFor(UI::ButtonName::OverflowButtons));
    auto* popup = root.findChild<UI::ToolOverflowPanel*>(UI::objectNameFor(UI::WidgetName::ResponsiveToolStripOverflowPanel));
    QVERIFY(overflow && popup);
    QVERIFY(pinned->isVisible() && first->isHidden() && second->isHidden() && third->isHidden() && fourth->isHidden());

    first->setFixedWidth(TOOL_WIDTH + SEPARATOR_WIDTH);
    QTest::mouseClick(overflow, Qt::LeftButton);
    QTRY_VERIFY(popup->isVisible());
    const QStringList fourItems{QStringLiteral("first"), QStringLiteral("second"), QStringLiteral("|"), QStringLiteral("third"), QStringLiteral("fourth")};
    QCOMPARE(popupOrder(*popup), fourItems);
    QCOMPARE(popup->contentWidget()->width(), 4 * TOOL_WIDTH + 2 * SEPARATOR_WIDTH + 4 * TOOL_SPACING);
    QCOMPARE(second->parentWidget(), popup->contentWidget());
    QCOMPARE(activations.size(), 0);

    first->setFixedWidth(TOOL_WIDTH);
    // A resize with a different overflow count closes the popup and restores the original widgets.
    strip.resize(95, BUTTON_SIZE);
    QTRY_VERIFY(!popup->isVisible());
    QCOMPARE(first->parentWidget(), &strip);
    QCOMPARE(second->parentWidget(), &strip);
    QCOMPARE(third->parentWidget(), &strip);
    QCOMPARE(fourth->parentWidget(), &strip);
    QVERIFY(first->isVisible() && second->isHidden() && third->isHidden() && fourth->isHidden());
    QVERIFY(pinned->x() < first->x() && first->x() < overflow->x());

    QTest::mouseClick(overflow, Qt::LeftButton);
    QTRY_VERIFY(popup->isVisible());
    const QStringList threeItems{QStringLiteral("second"), QStringLiteral("|"), QStringLiteral("third"), QStringLiteral("fourth")};
    QCOMPARE(popupOrder(*popup), threeItems);
    strip.resize(99, BUTTON_SIZE);
    QVERIFY(popup->isVisible());
    QCOMPARE(popupOrder(*popup), threeItems);

    QTest::mouseClick(second, Qt::LeftButton);
    QTRY_VERIFY(!popup->isVisible());
    QCOMPARE(activations.size(), 1);
    QCOMPARE(second->parentWidget(), &strip);
    QVERIFY(second->isHidden());

    strip.resize(124, BUTTON_SIZE);
    QVERIFY(overflow->isHidden());
    QVERIFY(pinned->isVisible() && first->isVisible() && second->isVisible() && third->isVisible() && fourth->isVisible());
    QVERIFY(pinned->x() < first->x() && first->x() < second->x() && second->x() < third->x() && third->x() < fourth->x());
    QTest::mouseClick(second, Qt::LeftButton);
    QCOMPARE(activations.size(), 2);
}

void ResponsiveToolStripTests::popupAbortsWhenReparentingChangesAvailability() {
    QWidget root;
    root.resize(300, 120);
    UI::ResponsiveToolStrip strip(BUTTON_SIZE, BUTTON_SIZE, &root);
    strip.resize(80, BUTTON_SIZE);
    const auto addButton = [&](const QString& name) {
        auto* button = new QPushButton(name, &strip);
        button->setObjectName(name);
        button->setFixedSize(TOOL_WIDTH, BUTTON_SIZE);
        strip.addItem(button);
        return button;
    };
    auto* first = addButton(QStringLiteral("first"));
    auto* second = addButton(QStringLiteral("second"));
    auto* third = addButton(QStringLiteral("third"));
    auto* fourth = addButton(QStringLiteral("fourth"));

    root.show();
    QVERIFY(QTest::qWaitForWindowExposed(&root));
    auto* overflow = strip.findChild<UI::ToolButton*>(UI::objectNameFor(UI::ButtonName::OverflowButtons));
    auto* popup = root.findChild<UI::ToolOverflowPanel*>(UI::objectNameFor(UI::WidgetName::ResponsiveToolStripOverflowPanel));
    QVERIFY(overflow && popup);
    QVERIFY(overflow->isVisible() && third->isHidden() && fourth->isHidden());

    bool availabilityChanged = false;
    ParentChangeObserver observer;
    observer.changed = [&]() {
        if (!availabilityChanged && third->parentWidget() == popup->contentWidget()) {
            availabilityChanged = true;
            strip.setItemAvailable(fourth, false);
        }
    };
    third->installEventFilter(&observer);
    QTest::mouseClick(overflow, Qt::LeftButton);
    QVERIFY(availabilityChanged);
    QVERIFY(popup->isHidden() && popupOrder(*popup).isEmpty());
    QCOMPARE(third->parentWidget(), &strip);
    QCOMPARE(fourth->parentWidget(), &strip);
    QVERIFY(first->isVisible() && second->isVisible() && third->isVisible() && fourth->isHidden());
    QVERIFY(overflow->isHidden());

    strip.setItemAvailable(fourth, true);
    QVERIFY(overflow->isVisible());
    QTest::mouseClick(overflow, Qt::LeftButton);
    QTRY_VERIFY(popup->isVisible());
    const QStringList expected{QStringLiteral("third"), QStringLiteral("fourth")};
    QCOMPARE(popupOrder(*popup), expected);
}

QTEST_MAIN(ResponsiveToolStripTests)

#include "ResponsiveToolStripTests.moc"
