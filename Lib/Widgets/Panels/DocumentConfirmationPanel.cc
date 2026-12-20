#include "DocumentConfirmationPanel.h"

#include "../../Appearance/Metrics.h"

#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QDir>
#include <QCloseEvent>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLayout>
#include <QPushButton>
#include <QStandardPaths>

namespace {
    constexpr qsizetype SAVE_PATH_BUTTON_COUNT = 3;
    constexpr qsizetype SAVE_PATH_CANCEL_BUTTON_INDEX = 2;
    constexpr qsizetype DOWNLOAD_BUTTON_COUNT = 2;
}

UI::DocumentConfirmationPanel::DocumentConfirmationPanel(
    const Operation operation, const DocumentInfo& document, QWidget *parent)
    : ModalPanel(operation == Operation::Delete ? TextId::DeleteDocumentConfirmationTitle
                : (operation == Operation::Download ? TextId::DownloadDocumentConfirmationTitle
                                                    : TextId::SaveDocumentConfirmationTitle),
                operation == Operation::SavePath
                     ? QSize(Metrics::SAVE_AS_DIALOG_WIDTH, Metrics::SAVE_AS_DIALOG_HEIGHT)
                     : QSize(Metrics::SAVE_DIALOG_WIDTH,
                             operation == Operation::Delete
                                 ? Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT
                                 : (operation == Operation::Download
                                        ? Metrics::DOWNLOAD_DIALOG_HEIGHT
                                        : Metrics::SAVE_DIALOG_HEIGHT)), parent),
      operation_(operation), document_(document) {
    switch (operation_) {
    case Operation::Delete:
        setWidgetName(*this, WidgetName::DocumentDeleteConfirmationPanel);
        break;
    case Operation::SavePath:
        setWidgetName(*this, WidgetName::DocumentSavePathPanel);
        break;
    case Operation::Download:
        setWidgetName(*this, WidgetName::DocumentDownloadPanel);
        break;
    }
    promptLabel_ = new QLabel(this);
    if (operation_ == Operation::Delete) {
        assignObjectName(*promptLabel_, QStringLiteral("ui.document.delete.prompt"));
    } else if (operation_ == Operation::SavePath) {
        setWidgetName(*promptLabel_, WidgetName::DocumentSaveConfirmationPrompt);
    } else {
        setWidgetName(*promptLabel_, WidgetName::DocumentDownloadPrompt);
    }
    promptLabel_->setWordWrap(true);
    if (operation_ == Operation::SavePath || operation_ == Operation::Download) {
        promptLabel_->setWordWrap(false);
    }
    promptLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(promptLabel_);
    if (operation_ == Operation::SavePath || operation_ == Operation::Download) {
        documentNameLabel_ = new QLabel(this);
        setWidgetName(*documentNameLabel_, operation_ == Operation::SavePath
                                               ? WidgetName::DocumentSavePathName
                                               : WidgetName::DocumentDownloadName);
        documentNameLabel_->setTextFormat(Qt::PlainText);
        documentNameLabel_->setWordWrap(false);
        QFont nameFont = documentNameLabel_->font();
        nameFont.setWeight(QFont::DemiBold);
        documentNameLabel_->setFont(nameFont);
        centralLayout()->addWidget(documentNameLabel_);
        centralLayout()->setSpacing(Metrics::SAVE_DIALOG_VERTICAL_SPACING);
        if (operation_ == Operation::SavePath) {
            addPathInput();
        }
    }
    if (operation_ == Operation::SavePath) {
        const auto buttons = addButtonRow(
            {TextId::FileSave, TextId::DiscardChanges, TextId::ParameterCancel},
            {QStringLiteral("ui.dialog.saveChanges"),
             QStringLiteral("ui.dialog.discardChanges"),
             QStringLiteral("ui.dialog.cancel")});
        if (buttons.size() == SAVE_PATH_BUTTON_COUNT) {
            QPushButton *saveButton = buttons.at(0);
            saveButton->setDefault(true);
            saveButton->setFocus(Qt::OtherFocusReason);
            connect(saveButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
            connect(buttons.at(1), &QPushButton::clicked, this, &DocumentConfirmationPanel::discard);
            connect(buttons.at(SAVE_PATH_CANCEL_BUTTON_INDEX), &QPushButton::clicked, this, &QWidget::close);
        }
    } else if (operation_ == Operation::Download) {
        const auto buttons = addButtonRow(
            {TextId::FileDownload, TextId::ParameterCancel},
            {QStringLiteral("ui.dialog.downloadDocument"), QStringLiteral("ui.dialog.cancel")});
        if (buttons.size() == DOWNLOAD_BUTTON_COUNT) {
            QPushButton *downloadButton = buttons.at(0);
            downloadButton->setDefault(true);
            downloadButton->setFocus(Qt::OtherFocusReason);
            connect(downloadButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
            connect(buttons.at(1), &QPushButton::clicked, this, &QWidget::close);
        }
    } else {
        auto *confirmButton = addButtons(TextId::ConfirmYes, TextId::ConfirmNo);
        if (confirmButton) {
            connect(confirmButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
        }
    }
    updatePrompt();
}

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

void UI::DocumentConfirmationPanel::changeEvent(QEvent *event) {
    ModalPanel::changeEvent(event);
    if (event->type() == QEvent::LanguageChange) {
        updatePrompt();
    }
}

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

void UI::DocumentConfirmationPanel::confirm() {
    if (operation_ == Operation::Download) {
        const auto id = document_.id;
        confirmed_ = true;
        close();
        emit downloadConfirmed(id);
        return;
    }
    const QString path = pathInput_ ? pathInput_->text() : document_.path;
    const auto id = document_.id;
    confirmed_ = true;
    close();
    emit confirmed(id, path);
}

void UI::DocumentConfirmationPanel::discard() {
    if (operation_ != Operation::SavePath || confirmed_) {
        return;
    }
    const auto id = document_.id;
    confirmed_ = true;
    close();
    emit discarded(id);
}

void UI::DocumentConfirmationPanel::updatePrompt() {
    if (operation_ == Operation::Delete) {
        promptLabel_->setText(TranslationManager::translatedText(
                                  TextId::DeleteDocumentConfirmationPrompt).arg(document_.name));
        updateDeletePanelSize();
        return;
    }

    const int horizontalInsets = Metrics::FRAMELESS_PANEL_LAYOUT_INSET * 2 +
                                 Metrics::MODAL_PANEL_INSET_LEFT +
                                 Metrics::MODAL_PANEL_INSET_RIGHT;
    const int availableWidth = qMax(Metrics::ZERO_SIZE, width() - horizontalInsets);
    const TextId promptId = operation_ == Operation::Download
                                ? TextId::DownloadDocumentConfirmationPrompt
                                : TextId::SaveDocumentConfirmationPrompt;
    const QString prompt = TranslationManager::translatedText(promptId);
    promptLabel_->setText(QFontMetrics(promptLabel_->font())
                              .elidedText(prompt, Qt::ElideRight, availableWidth));
    promptLabel_->setToolTip(prompt);
    if (documentNameLabel_) {
        documentNameLabel_->setText(QFontMetrics(documentNameLabel_->font())
                                        .elidedText(document_.name, Qt::ElideMiddle, availableWidth));
        documentNameLabel_->setToolTip(document_.name);
    }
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

