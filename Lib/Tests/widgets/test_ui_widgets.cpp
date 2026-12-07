#include <QtTest>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include "../Widgets/CommandConsole.h"
#include "../Widgets/RenameTabLineEdit.h"
#include "../Widgets/SettingsWidget.h"
#include "../PopUp/InputWidget.h"
#include "../PopUp/ConfirmDialog.h"

class UiWidgetsTest final : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void commandConsoleEmitsAndClearsOnReturn();
    void commandConsoleEmitsAndClearsOnButtonClick();
    void commandConsoleCanReplaceEditor();
    void inputWidgetEmitsEnteredText();
    void inputWidgetCheckboxDefaultsAndChanges();
    void settingsWidgetHasExpectedInitialState();
    void settingsWidgetLoadsClampsAndQueries();
    void settingsWidgetConstraintLookupIsCaseInsensitive();
    void confirmDialogExposesExpectedButtonsAndSignals();
};

void UiWidgetsTest::initTestCase() {
    Q_INIT_RESOURCE(resources);
}

void UiWidgetsTest::commandConsoleEmitsAndClearsOnReturn() {
    UI::CommandConsole console;
    auto *edit = console.findChild<QLineEdit*>("CommandLineEdit");
    QVERIFY(edit);
    QSignalSpy spy(&console, &UI::CommandConsole::sentCommandTriggered);
    edit->setText(QStringLiteral("line 42"));
    QTest::keyClick(edit, Qt::Key_Return);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("line 42"));
    QVERIFY(edit->text().isEmpty());
}

void UiWidgetsTest::commandConsoleEmitsAndClearsOnButtonClick() {
    UI::CommandConsole console;
    auto *edit = console.findChild<QLineEdit*>("CommandLineEdit");
    auto *button = console.findChild<QPushButton*>("CommandEnter");
    QVERIFY(edit && button);
    QSignalSpy spy(&console, &UI::CommandConsole::sentCommandTriggered);
    edit->setText(QStringLiteral("circle"));
    QTest::mouseClick(button, Qt::LeftButton);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.takeFirst().at(0).toString(), QStringLiteral("circle"));
    QVERIFY(edit->text().isEmpty());
}

void UiWidgetsTest::commandConsoleCanReplaceEditor() {
    UI::CommandConsole console;
    auto *replacement = new QLineEdit;
    replacement->setObjectName(QStringLiteral("ExternalEditor"));
    console.setLineEditEngine(replacement);
    QCOMPARE(console.findChild<QLineEdit*>("ExternalEditor"), replacement);
    QSignalSpy spy(&console, &UI::CommandConsole::sentCommandTriggered);
    replacement->setText(QStringLiteral("external"));
    QTest::keyClick(replacement, Qt::Key_Return);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toString(), QStringLiteral("external"));
    QVERIFY(replacement->text().isEmpty());
}

void UiWidgetsTest::inputWidgetEmitsEnteredText() {
    UI::InputWidget widget(QStringLiteral("Enter a name"));
    auto *edit = widget.findChild<QLineEdit*>("InputWidgetLineEdit");
    auto *ok = widget.findChild<QPushButton*>("InputWidgetOkButton");
    QVERIFY(edit && ok);
    QSignalSpy spy(&widget, &UI::InputWidget::inputEnteredTriggered);
    edit->setText(QStringLiteral("Project A"));
    QTest::mouseClick(ok, Qt::LeftButton);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toString(), QStringLiteral("Project A"));
}

void UiWidgetsTest::inputWidgetCheckboxDefaultsAndChanges() {
    UI::InputWidget widget(QStringLiteral("Question"));
    QVERIFY(!widget.isCheckBoxChecked());
    widget.setCheckBoxQuestion(QStringLiteral("Remember choice"));
    auto *check = widget.findChild<QCheckBox*>("InputWidgetCheckBox");
    QVERIFY(check);
    QVERIFY(!widget.isCheckBoxChecked());
    check->setChecked(true);
    QVERIFY(widget.isCheckBoxChecked());
    check->setChecked(false);
    QVERIFY(!widget.isCheckBoxChecked());
}

void UiWidgetsTest::settingsWidgetHasExpectedInitialState() {
    UI::SettingsWidget widget;
    QVERIFY(widget.autoConstraintsEnabled());
    QVERIFY(widget.constraintEnabled(QStringLiteral("Coincident")));
    QVERIFY(widget.constraintEnabled(QStringLiteral("parallel")));
    QVERIFY(!widget.constraintEnabled(QStringLiteral("not-a-constraint")));
}

void UiWidgetsTest::settingsWidgetLoadsClampsAndQueries() {
    UI::SettingsWidget widget;

    UI::Settings s;
    s.snap.gridStep               = 2.345;
    s.snap.snapStep               = 0.125;
    s.general.solver              = static_cast<UI::SolverType>(999); \
    s.snap.gridEnabled            = false;
    s.snap.snapEnabled            = true;
    s.general.notificationsEnabled = false;

    QSignalSpy spy(&widget, &UI::SettingsWidget::settingsChanged);

    widget.setSettings(s);

    QCOMPARE(spy.count(), 0);

    const UI::Settings out = widget.settings();

    QVERIFY(qAbs(out.snap.gridStep - 2.35) < 0.005);   // 234.5 → 235
    QVERIFY(qAbs(out.snap.snapStep - 0.13) < 0.005);   // 12.5  → 13

    QCOMPARE(out.snap.gridEnabled,             false);
    QCOMPARE(out.snap.snapEnabled,             true);
    QCOMPARE(out.general.notificationsEnabled, false);

    QCOMPARE(out.general.solver, UI::SolverType::NG);

    QVERIFY(widget.autoConstraintsEnabled());
    QVERIFY(widget.constraintEnabled(QStringLiteral("Coincident")));
    QVERIFY(!widget.constraintEnabled(QStringLiteral("unknown")));
}

void UiWidgetsTest::settingsWidgetConstraintLookupIsCaseInsensitive() {
    UI::SettingsWidget widget;

    QVERIFY(widget.constraintEnabled(QStringLiteral("Coincident")));
    QVERIFY(widget.constraintEnabled(QStringLiteral("COINCIDENT")));
    QVERIFY(widget.constraintEnabled(QStringLiteral("cOiNcIdEnT")));

    QVERIFY(widget.constraintEnabled(QStringLiteral("parallel")));
    QVERIFY(widget.constraintEnabled(QStringLiteral("Parallel")));
    QVERIFY(widget.constraintEnabled(QStringLiteral("PARALLEL")));

    QVERIFY(!widget.constraintEnabled(QStringLiteral("not-a-constraint")));
    QVERIFY(!widget.constraintEnabled(QStringLiteral("NOT-A-CONSTRAINT")));
}

void UiWidgetsTest::confirmDialogExposesExpectedButtonsAndSignals() {
    UI::ConfirmDialog dialog(QStringLiteral("Continue?"), QStringLiteral("Yes"), QStringLiteral("No"));
    auto *yes = dialog.findChild<QPushButton*>("ConfirmDialogYesButton");
    auto buttons = dialog.findChildren<QPushButton*>("ConfirmDialogNoButton");
    QVERIFY(yes);
    QCOMPARE(buttons.size(), 2); // No and Cancel currently share the same object name.
    dialog.setYesButtonText(QStringLiteral("Proceed"));
    dialog.setNoButtonText(QStringLiteral("Back"));
    QCOMPARE(yes->text(), QStringLiteral("Proceed"));
    QSignalSpy yesSpy(&dialog, &UI::ConfirmDialog::yesClicked);
    QSignalSpy noSpy(&dialog, &UI::ConfirmDialog::noClicked);
    QSignalSpy cancelSpy(&dialog, &UI::ConfirmDialog::cancelClicked);
    QTest::mouseClick(yes, Qt::LeftButton);
    QCOMPARE(yesSpy.count(), 1);
    QTest::mouseClick(buttons.at(0), Qt::LeftButton);
    QCOMPARE(noSpy.count() + cancelSpy.count(), 1);
}

QTEST_MAIN(UiWidgetsTest)
#include "test_ui_widgets.moc"
