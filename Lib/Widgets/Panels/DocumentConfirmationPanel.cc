#include "DocumentConfirmationPanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QEvent>
#include <QLabel>
#include <QLayout>
#include <QPushButton>

#ifndef OURPAINT_WASM
#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"

#include <QCloseEvent>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QStandardPaths>
#endif

UI::DocumentConfirmationPanel::DocumentConfirmationPanel(
    const Operation operation, const DocumentInfo& document, QWidget *parent)
#ifdef OURPAINT_WASM
    : ModalPanel(TextId::DeleteDocumentConfirmationTitle,
                 QSize(Metrics::SAVE_DIALOG_WIDTH, Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT), parent),
#else
    : ModalPanel(operation == Operation::Delete ? TextId::DeleteDocumentConfirmationTitle
                                                : TextId::SaveDocumentConfirmationTitle,
                operation == Operation::SavePath
                     ? QSize(Metrics::SAVE_AS_DIALOG_WIDTH, Metrics::SAVE_AS_DIALOG_HEIGHT)
                     : QSize(Metrics::SAVE_DIALOG_WIDTH, Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT), parent),
#endif
      operation_(operation), document_(document) {
    switch (operation_) {
    case Operation::Delete:
        setWidgetName(*this, WidgetName::DocumentDeleteConfirmationPanel);
        break;
#ifndef OURPAINT_WASM
    case Operation::SavePath:
        setWidgetName(*this, WidgetName::DocumentSavePathPanel);
        break;
#endif
    }
    promptLabel_ = new QLabel(this);
    if (operation_ == Operation::Delete) {
        assignObjectName(*promptLabel_, QStringLiteral("ui.document.delete.prompt"));
#ifndef OURPAINT_WASM
    } else {
        setWidgetName(*promptLabel_, WidgetName::DocumentSaveConfirmationPrompt);
#endif
    }
    promptLabel_->setWordWrap(true);
#ifndef OURPAINT_WASM
    if (operation_ == Operation::SavePath) {
        promptLabel_->setWordWrap(false);
    }
#endif
    promptLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(promptLabel_);
#ifndef OURPAINT_WASM
    if (operation_ == Operation::SavePath) {
        documentNameLabel_ = new QLabel(this);
        assignObjectName(*documentNameLabel_, QStringLiteral("ui.document.savePath.name"));
        documentNameLabel_->setTextFormat(Qt::PlainText);
        documentNameLabel_->setWordWrap(false);
        QFont nameFont = documentNameLabel_->font();
        nameFont.setWeight(QFont::DemiBold);
        documentNameLabel_->setFont(nameFont);
        centralLayout()->addWidget(documentNameLabel_);
        centralLayout()->setSpacing(Metrics::SAVE_DIALOG_VERTICAL_SPACING);
        addPathInput();
    }
    if (operation_ == Operation::SavePath) {
        const auto buttons = addButtonRow(
            {TextId::FileSave, TextId::DiscardChanges, TextId::ParameterCancel},
            {QStringLiteral("ui.dialog.saveChanges"),
             QStringLiteral("ui.dialog.discardChanges"),
             QStringLiteral("ui.dialog.cancel")});
        if (buttons.size() == 3) {
            QPushButton *saveButton = buttons.at(0);
            saveButton->setDefault(true);
            saveButton->setFocus(Qt::OtherFocusReason);
            connect(saveButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
            connect(buttons.at(1), &QPushButton::clicked, this, &DocumentConfirmationPanel::discard);
            connect(buttons.at(2), &QPushButton::clicked, this, &QWidget::close);
        }
    } else {
#endif
        auto *confirmButton = addButtons(TextId::ConfirmYes, TextId::ConfirmNo);
        if (confirmButton) {
            connect(confirmButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
        }
#ifndef OURPAINT_WASM
    }
#endif
    updatePrompt();
}

#ifndef OURPAINT_WASM
void UI::DocumentConfirmationPanel::setValidationError(const QString& message) {
    if (errorLabel_) {
        errorLabel_->setText(message);
        errorLabel_->show();
        const int panelHeight = qMax(Metrics::SAVE_AS_DIALOG_HEIGHT, layout()->sizeHint().height());
        setFixedSize(width(), panelHeight);
        present();
    }
}

void UI::DocumentConfirmationPanel::addPathInput() {
    auto *pathLabel = new QLabel(this);
    setWidgetName(*pathLabel, WidgetName::DocumentSavePathLabel);
    TranslationManager::instance().registerLabel(*pathLabel, TextId::SaveDocumentPathLabel);
    centralLayout()->addWidget(pathLabel);

    auto *pathLayout = new QHBoxLayout;
    pathLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                   Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    pathLayout->setSpacing(Metrics::SAVE_DIALOG_PATH_SPACING);
    pathInput_ = new QLineEdit(this);
    setWidgetName(*pathInput_, WidgetName::DocumentSavePathInput);
    pathInput_->setClearButtonEnabled(true);
    pathInput_->setText(document_.path);
    pathInput_->setProperty("uiSettingsInput", true);
    pathLayout->addWidget(pathInput_, 1);

    auto *directoryButton = new ToolButton(ButtonName::OpenDirectory, this);
    setWidgetName(*directoryButton, WidgetName::DocumentSavePathDirectoryButton);
    directoryButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    directoryButton->setFixedSize(Metrics::SAVE_DIALOG_PATH_BUTTON_SIZE,
                                  Metrics::SAVE_DIALOG_PATH_BUTTON_SIZE);
    pathLayout->addWidget(directoryButton);
    centralLayout()->addLayout(pathLayout);

    errorLabel_ = new QLabel(this);
    setWidgetName(*errorLabel_, WidgetName::DocumentSavePathError);
    errorLabel_->setWordWrap(true);
    errorLabel_->setTextFormat(Qt::PlainText);
    errorLabel_->setVisible(false);
    centralLayout()->addWidget(errorLabel_);

    TranslationManager::instance().registerLabel(*errorLabel_, TextId::InvalidSaveDocumentPath);
    connect(directoryButton, &QToolButton::clicked, this, &DocumentConfirmationPanel::browseForDirectory);
    connect(pathInput_, &QLineEdit::returnPressed, this, &DocumentConfirmationPanel::confirm);
    connect(pathInput_, &QLineEdit::textChanged, errorLabel_, &QWidget::hide);
}

#endif
void UI::DocumentConfirmationPanel::changeEvent(QEvent *event) {
    ModalPanel::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updatePrompt();
    }
}

#ifndef OURPAINT_WASM
void UI::DocumentConfirmationPanel::closeEvent(QCloseEvent *event) {
    ModalPanel::closeEvent(event);
    if (!confirmed_ && operation_ != Operation::Delete) {
        emit cancelled(document_.id);
    }
}

void UI::DocumentConfirmationPanel::browseForDirectory() {
    const QString currentPath = pathInput_->text().trimmed();
    QString currentDirectory = QFileInfo(currentPath).absolutePath();
    if (currentDirectory.isEmpty() || !QDir(currentDirectory).exists()) {
        currentDirectory = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    }
    const QString selectedDirectory = QFileDialog::getExistingDirectory(
        this, TranslationManager::translatedText(TextId::SettingsSelectDirectory), currentDirectory,
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (selectedDirectory.isEmpty()) {
        return;
    }

    QString fileName = QFileInfo(currentPath).fileName();
    if (fileName.isEmpty()) {
        fileName = document_.name;
    }
    pathInput_->setText(QDir(selectedDirectory).filePath(fileName));
}

#endif
void UI::DocumentConfirmationPanel::confirm() {
#ifdef OURPAINT_WASM
    const QString path = document_.path;
#else
    const QString path = pathInput_ ? pathInput_->text() : document_.path;
    confirmed_ = true;
#endif
    const auto id = document_.id;
    close();
    emit confirmed(id, path);
}

#ifndef OURPAINT_WASM
void UI::DocumentConfirmationPanel::discard() {
    if (operation_ != Operation::SavePath || confirmed_) {
        return;
    }
    const auto id = document_.id;
    confirmed_ = true;
    close();
    emit discarded(id);
}

#endif
void UI::DocumentConfirmationPanel::updatePrompt() {
    if (operation_ == Operation::Delete) {
        promptLabel_->setText(TranslationManager::translatedText(
                                  TextId::DeleteDocumentConfirmationPrompt).arg(document_.name));
        updateDeletePanelSize();
        return;
    }

#ifndef OURPAINT_WASM
    const int horizontalInsets = Metrics::FRAMELESS_PANEL_LAYOUT_INSET * 2 +
                                 Metrics::MODAL_PANEL_INSET_LEFT +
                                 Metrics::MODAL_PANEL_INSET_RIGHT;
    const int availableWidth = qMax(Metrics::ZERO_SIZE, width() - horizontalInsets);
    const QString prompt = TranslationManager::translatedText(TextId::SaveDocumentConfirmationPrompt);
    promptLabel_->setText(QFontMetrics(promptLabel_->font())
                              .elidedText(prompt, Qt::ElideRight, availableWidth));
    promptLabel_->setToolTip(prompt);
    documentNameLabel_->setText(QFontMetrics(documentNameLabel_->font())
                                    .elidedText(document_.name, Qt::ElideMiddle, availableWidth));
    documentNameLabel_->setToolTip(document_.name);
#endif
}

void UI::DocumentConfirmationPanel::updateDeletePanelSize() {
    promptLabel_->setMinimumWidth(Metrics::ZERO_SIZE);
    promptLabel_->setMaximumWidth(Metrics::SAVE_DIALOG_WIDTH -
                                  Metrics::MODAL_PANEL_INSET_LEFT -
                                  Metrics::MODAL_PANEL_INSET_RIGHT);
    const int panelHeight = qMax(Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT,
                                 layout()->sizeHint().height());
    setFixedSize(Metrics::SAVE_DIALOG_WIDTH, panelHeight);
}

