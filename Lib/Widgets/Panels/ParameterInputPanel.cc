#include "ParameterInputPanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>

UI::ParameterInputPanel::ParameterInputPanel(
    const DocumentID documentId, const ConstraintType constraint, QWidget *parent)
    : ModalPanel(TextId::ParameterTitle,
                 QSize(Metrics::PARAMETER_DIALOG_WIDTH, Metrics::PARAMETER_DIALOG_HEIGHT), parent),
      documentId_(documentId), constraint_(constraint) {
    setWidgetName(*this, WidgetName::ParameterInputPanel);

    constraintLabel_ = new QLabel(this);
    setWidgetName(*constraintLabel_, WidgetName::ParameterNameLabel);
    constraintLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(constraintLabel_);

    valueInput_ = new QLineEdit(this);
    setWidgetName(*valueInput_, WidgetName::ParameterValueInput);
    valueInput_->setProperty("uiSettingsInput", true);
    valueInput_->setMaxLength(Metrics::PARAMETER_INPUT_MAX_LENGTH);
    valueInput_->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("(?:0|[1-9][0-9]*)(?:[.,][0-9]+)?")), valueInput_));
    centralLayout()->addWidget(valueInput_);

    auto *applyButton = addButtons(TextId::ParameterApply, TextId::ParameterCancel);
    applyButton->setEnabled(false);
    connect(valueInput_, &QLineEdit::textChanged, this, [this, applyButton]() {
        applyButton->setEnabled(valueInput_->hasAcceptableInput());
    });
    connect(valueInput_, &QLineEdit::returnPressed, this, &ParameterInputPanel::acceptParameter);
    connect(applyButton, &QPushButton::clicked, this, &ParameterInputPanel::acceptParameter);
    updateConstraintName();
}

void UI::ParameterInputPanel::changeEvent(QEvent *event) {
    ModalPanel::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updateConstraintName();
    }
}

void UI::ParameterInputPanel::acceptParameter() {
    if (!valueInput_->hasAcceptableInput()) {
        return;
    }

    QString normalizedValue = valueInput_->text();
    normalizedValue.replace(QLatin1Char(','), QLatin1Char('.'));
    bool conversionSucceeded = false;
    const double value = normalizedValue.toDouble(&conversionSucceeded);
    if (!conversionSucceeded) {
        return;
    }

    close();
    emit parameterAccepted(documentId_, constraint_, value);
}

void UI::ParameterInputPanel::updateConstraintName() {
    constraintLabel_->setText(displayName(constraint_));
}
