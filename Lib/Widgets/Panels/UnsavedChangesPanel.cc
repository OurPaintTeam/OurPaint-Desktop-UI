#include "UnsavedChangesPanel.h"

#include <QCloseEvent>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>

#include "../../Appearance/Metrics/DialogMetrics.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WindowMetrics.h"
#include "../../Controls/PlainToolTip.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

UI::UnsavedChangesPanel::UnsavedChangesPanel(const DocumentInfo &document, QWidget *parent)
    : ModalPanel(TextId::UnsavedChangesTitle, QSize(Metrics::Dialogs::UNSAVED_CHANGES_DIALOG_WIDTH, Metrics::Dialogs::UNSAVED_CHANGES_DIALOG_HEIGHT), parent),
      documentId_(document.id),
      documentName_(document.name) {
    setWidgetName(*this, WidgetName::UnsavedChangesPanel);
    centralLayout()->setSpacing(Metrics::Dialogs::UNSAVED_CHANGES_CONTENT_SPACING);

    promptLabel_ = new QLabel(this);
    assignObjectName(*promptLabel_, QStringLiteral("ui.document.unsaved.prompt"));
    promptLabel_->setWordWrap(false);
    promptLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(promptLabel_);

    documentNameLabel_ = new QLabel(this);
    assignObjectName(*documentNameLabel_, QStringLiteral("ui.document.unsaved.name"));
    documentNameLabel_->setTextFormat(Qt::PlainText);
    documentNameLabel_->setWordWrap(false);
    QFont nameFont = documentNameLabel_->font();
    nameFont.setWeight(QFont::DemiBold);
    documentNameLabel_->setFont(nameFont);
    centralLayout()->addWidget(documentNameLabel_);
    updatePrompt();

    auto *buttonLayout = new QHBoxLayout;
    buttonLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                     Metrics::Geometry::ZERO_INSET);
    buttonLayout->setSpacing(Metrics::Dialogs::MODAL_PANEL_SPACING);
    buttonLayout->addStretch(1);

    const auto addButton = [this, buttonLayout](const TextId textId, const QString &objectName) {
        auto *button = new QPushButton(this);
        assignObjectName(*button, objectName);
        button->setMinimumWidth(Metrics::Dialogs::MODAL_BUTTON_MINIMUM_WIDTH);
        button->setAttribute(Qt::WA_Hover, true);
        button->setMouseTracking(true);
        button->setAutoDefault(false);
        TranslationManager::instance().registerButtonText(*button, textId);
        buttonLayout->addWidget(button);
        return button;
    };

    auto *saveButton = addButton(TextId::FileSave, QStringLiteral("ui.dialog.saveChanges"));
    saveButton->setDefault(true);
    saveButton->setFocus(Qt::OtherFocusReason);
    auto *discardButton = addButton(TextId::DiscardChanges, QStringLiteral("ui.dialog.discardChanges"));
    auto *cancelButton = addButton(TextId::ParameterCancel, QStringLiteral("ui.dialog.cancel"));
    centralLayout()->addLayout(buttonLayout);

    connect(saveButton, &QPushButton::clicked, this, [this] { choose(UnsavedChangesChoice::Save); });
    connect(discardButton, &QPushButton::clicked, this, [this] { choose(UnsavedChangesChoice::Discard); });
    connect(cancelButton, &QPushButton::clicked, this, [this] { choose(UnsavedChangesChoice::Cancel); });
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
    const QString prompt = TranslationManager::translatedText(TextId::UnsavedChangesPrompt);
    const int horizontalInsets =
        Metrics::Window::FRAMELESS_PANEL_LAYOUT_INSET * 2 + Metrics::Dialogs::MODAL_PANEL_INSET_LEFT + Metrics::Dialogs::MODAL_PANEL_INSET_RIGHT;
    const int availableWidth = qMax(Metrics::Geometry::ZERO_SIZE, width() - horizontalInsets);
    promptLabel_->setText(prompt);
    documentNameLabel_->setText(QFontMetrics(documentNameLabel_->font()).elidedText(documentName_, Qt::ElideMiddle, availableWidth));
    documentNameLabel_->setToolTip(UI::Detail::plainToolTip(documentName_));
}
