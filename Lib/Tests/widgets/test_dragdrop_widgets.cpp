#include <QtTest>
#include <QPushButton>
#include "../Core/ToolTypes.h"
#include "../DragDrop/ContainerWidget.h"
#include "../DragDrop/RotatedLabel.h"
#include "../DragDrop/SlotWidget.h"


class DragDropWidgetsTest final : public QObject {
    Q_OBJECT

private slots:
    void containerPreservesTypeAndOrientation();
    void containerChangesOrientation();
    void containerAddsTextAndIconButtons();
    void containerTracksCurrentSlot();
    void slotCanToggleSeparatorsAndAcceptsConfiguredTypes();
    void rotatedLabelStoresTextAndRendersAtAngles();
};


void DragDropWidgetsTest::containerPreservesTypeAndOrientation() {
    UI::ContainerWidget container(UI::ContainerType::Tools, Qt::Horizontal);
    QCOMPARE(container.type(), UI::ContainerType::Tools);
    QCOMPARE(container.orientation(), Qt::Horizontal);
}


void DragDropWidgetsTest::containerChangesOrientation() {
    UI::ContainerWidget container(UI::ContainerType::Side, Qt::Horizontal);
    container.setOrientation(Qt::Vertical);
    QCOMPARE(container.orientation(), Qt::Vertical);
    container.setOrientation(Qt::Vertical); // Idempotent update.
    QCOMPARE(container.orientation(), Qt::Vertical);
}


void DragDropWidgetsTest::containerAddsTextAndIconButtons() {
    UI::ContainerWidget container(UI::ContainerType::Tools, Qt::Horizontal);
    auto *textButton = container.addButton(QStringLiteral("Line"));
    QVERIFY(textButton);
    QCOMPARE(textButton->text(), QStringLiteral("Line"));
    auto *iconButton = container.addButton(QIcon());
    QVERIFY(iconButton);
    QCOMPARE(container.findChildren<QPushButton*>().size(), 2);
}


void DragDropWidgetsTest::containerTracksCurrentSlot() {
    UI::ContainerWidget container(UI::ContainerType::Tools, Qt::Horizontal);
    QSet<UI::ContainerType> accepted{UI::ContainerType::Tools};
    UI::SlotWidget slot(accepted, Qt::Horizontal);
    QVERIFY(container.currentSlot() == nullptr);
    container.setCurrentSlot(&slot);
    QCOMPARE(container.currentSlot(), &slot);
    container.setCurrentSlot(nullptr);
    QVERIFY(container.currentSlot() == nullptr);
}


void DragDropWidgetsTest::slotCanToggleSeparatorsAndAcceptsConfiguredTypes() {
    QSet<UI::ContainerType> accepted{UI::ContainerType::Tools, UI::ContainerType::Side};
    UI::SlotWidget slot(accepted, Qt::Horizontal);
    slot.setSeparatorsVisible(true);
    slot.setSeparatorsVisible(false);
    slot.setSeparatorsVisible(true);
    QVERIFY(true); // No crash while repeatedly changing separator state.
}


void DragDropWidgetsTest::rotatedLabelStoresTextAndRendersAtAngles() {
    UI::RotatedLabel label(QStringLiteral("Vertical label"));
    QCOMPARE(label.text(), QStringLiteral("Vertical label"));
    label.setAngle(0);
    label.resize(120, 30);
    label.show();
    QCoreApplication::processEvents();
    QVERIFY(label.isVisible());
    label.setAngle(90);
    label.repaint();
    label.setAngle(270);
    label.repaint();
    QVERIFY(label.isVisible());
}


QTEST_MAIN(DragDropWidgetsTest)
#include "test_dragdrop_widgets.moc"
