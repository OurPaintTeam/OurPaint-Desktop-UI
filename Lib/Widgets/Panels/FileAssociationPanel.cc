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
    assignObjectName(*this, QStringLiteral("ui.panel.fileAssociation"));
    setResizeEnabled(false);
    setFixedSize(Metrics::FOUR_HUNDRED_TWENTY_PIXELS,
                 Metrics::TWO_HUNDRED_FIFTY_PIXELS);
    setWindowModality(Qt::ApplicationModal);
    setAttribute(Qt::WA_DeleteOnClose);

    centralLayout()->setContentsMargins(Metrics::MODAL_PANEL_INSET_LEFT,
                                        Metrics::MODAL_PANEL_INSET_TOP,
                                        Metrics::MODAL_PANEL_INSET_RIGHT,
                                        Metrics::MODAL_PANEL_INSET_BOTTOM);
    centralLayout()->setSpacing(Metrics::MODAL_PANEL_SPACING);

    auto *prompt = new QLabel(this);
    assignObjectName(*prompt, QStringLiteral("ui.panel.fileAssociation.prompt"));
    prompt->setTextFormat(Qt::PlainText);
    prompt->setWordWrap(true);
    const auto updatePrompt = [prompt, extension = fileExtension_]() {
        prompt->setText(TranslationManager::translatedText(TextId::FileAssociationPrompt)
                            .arg(extension));
    };
    connect(&TranslationManager::instance(), &TranslationManager::languageChanged,
            prompt, updatePrompt);
    updatePrompt();
    centralLayout()->addWidget(prompt, 1);

    dontAskAgain_ = new QCheckBox(this);
    assignObjectName(*dontAskAgain_, QStringLiteral("ui.panel.fileAssociation.dontAskAgain"));
    TranslationManager::instance().registerButtonText(
        *dontAskAgain_, TextId::FileAssociationDontAskAgain);
    centralLayout()->addWidget(dontAskAgain_);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                  Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    buttonRow->setSpacing(Metrics::MODAL_PANEL_SPACING);
    buttonRow->addStretch(1);

    auto *registerButton = new QPushButton(this);
    assignObjectName(*registerButton, QStringLiteral("ui.panel.fileAssociation.register"));
    registerButton->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
    registerButton->setAutoDefault(false);
    TranslationManager::instance().registerButtonText(
        *registerButton, TextId::FileAssociationRegister);
    connect(registerButton, &QPushButton::clicked, this, [this]() { choose(true); });
    buttonRow->addWidget(registerButton);

    auto *notNowButton = new QPushButton(this);
    assignObjectName(*notNowButton, QStringLiteral("ui.panel.fileAssociation.notNow"));
    notNowButton->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
    notNowButton->setAutoDefault(false);
    TranslationManager::instance().registerButtonText(
        *notNowButton, TextId::FileAssociationNotNow);
    connect(notNowButton, &QPushButton::clicked, this, [this]() { choose(false); });
    buttonRow->addWidget(notNowButton);
    centralLayout()->addLayout(buttonRow);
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
