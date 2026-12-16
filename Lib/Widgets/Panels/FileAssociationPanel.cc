#include "FileAssociationPanel.h"

#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <utility>

UI::FileAssociationPanel::FileAssociationPanel(QString fileExtension, QWidget *parent)
    : BaseFramelessPanel(TextId::FileAssociationTitle, parent),
      fileExtension_(std::move(fileExtension)) {
    setWidgetName(*this, WidgetName::FileAssociationPanel);
    setResizeEnabled(false);
    setFixedSize(Metrics::FOUR_HUNDRED_TWENTY_PIXELS,
                 Metrics::FILE_ASSOCIATION_PANEL_HEIGHT);
    setWindowModality(Qt::ApplicationModal);
    setAttribute(Qt::WA_DeleteOnClose);

    centralLayout()->setContentsMargins(Metrics::MODAL_PANEL_INSET_LEFT,
                                        Metrics::MODAL_PANEL_INSET_TOP,
                                        Metrics::MODAL_PANEL_INSET_RIGHT,
                                        Metrics::MODAL_PANEL_INSET_BOTTOM);
    centralLayout()->setSpacing(Metrics::MODAL_PANEL_SPACING);

    auto *prompt = new QLabel(this);
    setWidgetName(*prompt, WidgetName::FileAssociationPrompt);
    prompt->setTextFormat(Qt::PlainText);
    prompt->setWordWrap(true);
    const auto updatePrompt = [prompt, extension = fileExtension_]() {
        prompt->setText(TranslationManager::translatedText(TextId::FileAssociationPrompt)
                            .arg(extension));
    };
    connect(&TranslationManager::instance(), &TranslationManager::languageChanged,
            prompt, updatePrompt);
    updatePrompt();
    centralLayout()->addWidget(prompt);

    auto *dontAskAgainRow = new QHBoxLayout;
    dontAskAgainRow->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                        Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    dontAskAgainRow->setSpacing(Metrics::CHECKBOX_LABEL_SPACING);

    dontAskAgain_ = new QCheckBox(this);
    setWidgetName(*dontAskAgain_, WidgetName::FileAssociationDontAskAgainCheckBox);
    dontAskAgain_->setProperty("uiFileAssociationCheckBox", true);
    dontAskAgain_->setFixedSize(Metrics::FILE_ASSOCIATION_CHECKBOX_CONTROL_SIZE,
                                Metrics::FILE_ASSOCIATION_CHECKBOX_CONTROL_SIZE);
    dontAskAgain_->setAttribute(Qt::WA_Hover, true);
    dontAskAgain_->setMouseTracking(true);
    dontAskAgainRow->addWidget(dontAskAgain_);

    auto *dontAskAgainLabel = new QLabel(this);
    setWidgetName(*dontAskAgainLabel, WidgetName::FileAssociationDontAskAgainLabel);
    dontAskAgainLabel->setTextFormat(Qt::PlainText);
    dontAskAgainLabel->setAttribute(Qt::WA_TransparentForMouseEvents);
    TranslationManager::instance().registerLabel(*dontAskAgainLabel,
                                                 TextId::FileAssociationDontAskAgain);
    const auto updateAccessibleName = [this]() {
        dontAskAgain_->setAccessibleName(
            TranslationManager::translatedText(TextId::FileAssociationDontAskAgain));
    };
    connect(&TranslationManager::instance(), &TranslationManager::languageChanged,
            dontAskAgain_, updateAccessibleName);
    updateAccessibleName();
    dontAskAgainRow->addWidget(dontAskAgainLabel);
    dontAskAgainRow->addStretch(1);
    centralLayout()->addLayout(dontAskAgainRow);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                  Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    buttonRow->setSpacing(Metrics::MODAL_PANEL_SPACING);
    buttonRow->addStretch(1);

    auto *registerButton = new QPushButton(this);
    setWidgetName(*registerButton, WidgetName::FileAssociationRegisterButton);
    registerButton->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
    registerButton->setAttribute(Qt::WA_Hover, true);
    registerButton->setMouseTracking(true);
    registerButton->setAutoDefault(false);
    TranslationManager::instance().registerButtonText(
        *registerButton, TextId::FileAssociationRegister);
    connect(registerButton, &QPushButton::clicked, this, [this]() { choose(true); });
    buttonRow->addWidget(registerButton);

    auto *notNowButton = new QPushButton(this);
    setWidgetName(*notNowButton, WidgetName::FileAssociationNotNowButton);
    notNowButton->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
    notNowButton->setAttribute(Qt::WA_Hover, true);
    notNowButton->setMouseTracking(true);
    notNowButton->setAutoDefault(false);
    notNowButton->setDefault(true);
    TranslationManager::instance().registerButtonText(
        *notNowButton, TextId::FileAssociationNotNow);
    connect(notNowButton, &QPushButton::clicked, this, [this]() { choose(false); });
    buttonRow->addWidget(notNowButton);
    centralLayout()->addLayout(buttonRow);
    notNowButton->setFocus(Qt::OtherFocusReason);
}

void UI::FileAssociationPanel::closeEvent(QCloseEvent *event) {
    if (!choiceCompleted_) {
        choiceCompleted_ = true;
        emit choiceMade(false, dontAskAgain_ && dontAskAgain_->isChecked());
    }
    QWidget::closeEvent(event);
}

void UI::FileAssociationPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        choose(false);
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        close();
        event->accept();
        return;
    }
    BaseFramelessPanel::keyPressEvent(event);
}

void UI::FileAssociationPanel::choose(const bool registerAssociation) {
    if (choiceCompleted_) {
        return;
    }
    choiceCompleted_ = true;
    emit choiceMade(registerAssociation, dontAskAgain_ && dontAskAgain_->isChecked());
    close();
}
