#include "UnsavedChangesPanel.h"

#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

#include <QCloseEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

UI::UnsavedChangesPanel::UnsavedChangesPanel(const DocumentInfo& document, QWidget *parent)
    : ModalPanel(TextId::UnsavedChangesTitle,
                 QSize(Metrics::UNSAVED_CHANGES_DIALOG_WIDTH,
                       Metrics::UNSAVED_CHANGES_DIALOG_HEIGHT), parent),
      documentId_(document.id), documentName_(document.name) {
    setWidgetName(*this, WidgetName::UnsavedChangesPanel);

    promptLabel_ = new QLabel(this);
    assignObjectName(*promptLabel_, QStringLiteral("ui.document.unsaved.prompt"));
    promptLabel_->setWordWrap(true);
    promptLabel_->setTextFormat(Qt::PlainText);
    updatePrompt();
    centralLayout()->addWidget(promptLabel_, 1);

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    buttonLayout->setSpacing(Metrics::MODAL_PANEL_SPACING);
    buttonLayout->addStretch(1);

    const auto addButton = [this, buttonLayout](const TextId textId, const QString& objectName) {
        auto *button = new QPushButton(this);
        assignObjectName(*button, objectName);
        button->setMinimumWidth(Metrics::MODAL_BUTTON_MINIMUM_WIDTH);
        button->setAttribute(Qt::WA_Hover, true);
        button->setMouseTracking(true);
        button->setAutoDefault(false);
        TranslationManager::instance().registerButtonText(*button, textId);
        buttonLayout->addWidget(button);
        return button;
    };

    auto *saveButton = addButton(TextId::FileSave, QStringLiteral("ui.dialog.saveChanges"));
    auto *discardButton = addButton(TextId::DiscardChanges,
                                    QStringLiteral("ui.dialog.discardChanges"));
    auto *cancelButton = addButton(TextId::ParameterCancel, QStringLiteral("ui.dialog.cancel"));
    centralLayout()->addLayout(buttonLayout);

    connect(saveButton, &QPushButton::clicked, this, [this] {
        choose(UnsavedChangesChoice::Save);
    });
    connect(discardButton, &QPushButton::clicked, this, [this] {
        choose(UnsavedChangesChoice::Discard);
    });
    connect(cancelButton, &QPushButton::clicked, this, [this] {
        choose(UnsavedChangesChoice::Cancel);
    });
}

void UI::UnsavedChangesPanel::closeEvent(QCloseEvent *event) {
    ModalPanel::closeEvent(event);
    if (!choiceEmitted_) {
        choiceEmitted_ = true;
        emit choiceMade(documentId_, UnsavedChangesChoice::Cancel);
    }
}

void UI::UnsavedChangesPanel::changeEvent(QEvent *event) {
    ModalPanel::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updatePrompt();
    }
}

void UI::UnsavedChangesPanel::choose(const UnsavedChangesChoice choice) {
    if (choiceEmitted_) {
        return;
    }
    choiceEmitted_ = true;
    close();
    emit choiceMade(documentId_, choice);
}

void UI::UnsavedChangesPanel::updatePrompt() {
    promptLabel_->setText(TranslationManager::translatedText(TextId::UnsavedChangesPrompt)
                              .arg(documentName_));
}
