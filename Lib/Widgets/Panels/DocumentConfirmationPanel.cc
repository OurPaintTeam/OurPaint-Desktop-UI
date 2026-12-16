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
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLayout>
#include <QPushButton>
#include <QStandardPaths>

UI::DocumentConfirmationPanel::DocumentConfirmationPanel(
    const Operation operation, const DocumentInfo& document, QWidget *parent)
    : ModalPanel(operation == Operation::Delete ? TextId::DeleteDocumentConfirmationTitle
                                                : TextId::SaveDocumentConfirmationTitle,
                operation == Operation::SavePath
                     ? QSize(Metrics::SAVE_AS_DIALOG_WIDTH, Metrics::SAVE_AS_DIALOG_HEIGHT)
                     : QSize(Metrics::SAVE_DIALOG_WIDTH, Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT), parent),
      operation_(operation), document_(document) {
    switch (operation_) {
    case Operation::Delete:
        setWidgetName(*this, WidgetName::DocumentDeleteConfirmationPanel);
        break;
    case Operation::SavePath:
        setWidgetName(*this, WidgetName::DocumentSavePathPanel);
        break;
    }
    promptLabel_ = new QLabel(this);
    if (operation_ == Operation::Delete) {
        assignObjectName(*promptLabel_, QStringLiteral("ui.document.delete.prompt"));
    } else {
        setWidgetName(*promptLabel_, WidgetName::DocumentSaveConfirmationPrompt);
    }
    promptLabel_->setWordWrap(operation_ != Operation::Delete);
    promptLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(promptLabel_);
    if (operation_ == Operation::SavePath) {
        addPathInput();
    }
    auto *yes = addButtons(TextId::ConfirmYes, TextId::ConfirmNo);
    if (operation_ == Operation::SavePath) {
        yes->setDefault(true);
        yes->setFocus(Qt::OtherFocusReason);
    }
    connect(yes, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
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
    const QString path = pathInput_ ? pathInput_->text() : document_.path;
    const auto id = document_.id;
    confirmed_ = true;
    close();
    emit confirmed(id, path);
}

void UI::DocumentConfirmationPanel::updatePrompt() {
    const auto prompt = operation_ == Operation::Delete ? TextId::DeleteDocumentConfirmationPrompt
                                                        : TextId::SaveDocumentConfirmationPrompt;
    promptLabel_->setText(TranslationManager::translatedText(prompt).arg(document_.name));
    if (operation_ == Operation::Delete) {
        updateDeletePanelSize();
    }
}

void UI::DocumentConfirmationPanel::updateDeletePanelSize() {
    promptLabel_->setMinimumWidth(Metrics::ZERO_SIZE);
    const int promptWidth = promptLabel_->fontMetrics().horizontalAdvance(promptLabel_->text());
    promptLabel_->setMinimumWidth(promptWidth);

    const int panelInsets = Metrics::FRAMELESS_PANEL_LAYOUT_INSET * Metrics::TWO_PIXELS +
                            Metrics::MODAL_PANEL_INSET_LEFT + Metrics::MODAL_PANEL_INSET_RIGHT;
    const int panelWidth = qMax(promptWidth + panelInsets, layout()->sizeHint().width());
    const int panelHeight = qMax(Metrics::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT,
                                 layout()->sizeHint().height());
    setFixedSize(panelWidth, panelHeight);
}

