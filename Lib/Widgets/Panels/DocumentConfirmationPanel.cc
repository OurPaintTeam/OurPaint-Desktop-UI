#include "DocumentConfirmationPanel.h"

#include <QCloseEvent>
#include <QDir>
#include <QEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QStandardPaths>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/DialogMetrics.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WindowMetrics.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/PlainToolTip.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

namespace {
constexpr qsizetype SAVE_PATH_BUTTON_COUNT = 3;
constexpr qsizetype SAVE_PATH_CANCEL_BUTTON_INDEX = 2;
constexpr qsizetype DOWNLOAD_BUTTON_COUNT = 2;

using Operation = UI::DocumentConfirmationPanel::Operation;
UI::TextId titleFor(Operation operation) {
    switch (operation) {
        case Operation::Delete:
            return UI::TextId::DeleteDocumentConfirmationTitle;
        case Operation::Download:
            return UI::TextId::DownloadDocumentConfirmationTitle;
        case Operation::SaveAs:
        case Operation::SavePath:
            return UI::TextId::SaveDocumentConfirmationTitle;
    }
    Q_UNREACHABLE();
}

QSize sizeFor(Operation operation) {
    using namespace UI::Metrics::Dialogs;
    switch (operation) {
        case Operation::Delete:
            return {SAVE_DIALOG_WIDTH, DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT};
        case Operation::Download:
            return {SAVE_DIALOG_WIDTH, DOWNLOAD_DIALOG_HEIGHT};
        case Operation::SaveAs:
        case Operation::SavePath:
            return {SAVE_AS_DIALOG_WIDTH, SAVE_AS_DIALOG_HEIGHT};
    }
    Q_UNREACHABLE();
}
}  // namespace

UI::DocumentConfirmationPanel::DocumentConfirmationPanel(const Operation operation, const DocumentInfo &document, QWidget *parent)
    : ModalPanel(titleFor(operation), sizeFor(operation), parent), operation_(operation), document_(document) {
    switch (operation_) {
        case Operation::Delete:
            setWidgetName(*this, WidgetName::DocumentDeleteConfirmationPanel);
            break;
        case Operation::SaveAs:
        case Operation::SavePath:
            setWidgetName(*this, WidgetName::DocumentSavePathPanel);
            break;
        case Operation::Download:
            setWidgetName(*this, WidgetName::DocumentDownloadPanel);
            break;
    }
    const bool pathDialog = operation_ == Operation::SavePath || operation_ == Operation::SaveAs;
    promptLabel_ = new QLabel(this);
    if (operation_ == Operation::Delete) {
        assignObjectName(*promptLabel_, QStringLiteral("ui.document.delete.prompt"));
    } else if (pathDialog) {
        setWidgetName(*promptLabel_, WidgetName::DocumentSaveConfirmationPrompt);
    } else {
        setWidgetName(*promptLabel_, WidgetName::DocumentDownloadPrompt);
    }
    promptLabel_->setWordWrap(operation_ == Operation::Delete);
    promptLabel_->setTextFormat(Qt::PlainText);
    centralLayout()->addWidget(promptLabel_);
    if (pathDialog || operation_ == Operation::Download) {
        documentNameLabel_ = new QLabel(this);
        setWidgetName(*documentNameLabel_, pathDialog ? WidgetName::DocumentSavePathName : WidgetName::DocumentDownloadName);
        documentNameLabel_->setTextFormat(Qt::PlainText);
        documentNameLabel_->setWordWrap(false);
        QFont nameFont = documentNameLabel_->font();
        nameFont.setWeight(QFont::DemiBold);
        documentNameLabel_->setFont(nameFont);
        centralLayout()->addWidget(documentNameLabel_);
        centralLayout()->setSpacing(Metrics::Dialogs::SAVE_DIALOG_VERTICAL_SPACING);
        if (pathDialog) {
            addPathInput();
        }
    }
    if (operation_ == Operation::SaveAs) {
        if (auto *button = addButtons(TextId::FileSave, TextId::ParameterCancel)) {
            button->setDefault(true);
            connect(button, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
        }
    } else if (operation_ == Operation::SavePath) {
        const auto buttons =
            addButtonRow({TextId::FileSave, TextId::DiscardChanges, TextId::ParameterCancel},
                         {QStringLiteral("ui.dialog.saveChanges"), QStringLiteral("ui.dialog.discardChanges"), QStringLiteral("ui.dialog.cancel")});
        if (buttons.size() == SAVE_PATH_BUTTON_COUNT) {
            QPushButton *saveButton = buttons.at(0);
            saveButton->setDefault(true);
            saveButton->setFocus(Qt::OtherFocusReason);
            connect(saveButton, &QPushButton::clicked, this, &DocumentConfirmationPanel::confirm);
            connect(buttons.at(1), &QPushButton::clicked, this, &DocumentConfirmationPanel::discard);
            connect(buttons.at(SAVE_PATH_CANCEL_BUTTON_INDEX), &QPushButton::clicked, this, &QWidget::close);
        }
    } else if (operation_ == Operation::Download) {
        const auto buttons =
            addButtonRow({TextId::FileDownload, TextId::ParameterCancel}, {QStringLiteral("ui.dialog.downloadDocument"), QStringLiteral("ui.dialog.cancel")});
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

void UI::DocumentConfirmationPanel::setValidationError(const QString &message) {
    if (errorLabel_) {
        errorLabel_->setText(message);
        errorLabel_->show();
        const int panelHeight = qMax(Metrics::Dialogs::SAVE_AS_DIALOG_HEIGHT, layout()->sizeHint().height());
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
    pathLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    pathLayout->setSpacing(Metrics::Dialogs::SAVE_DIALOG_PATH_SPACING);
    pathInput_ = new QLineEdit(this);
    setWidgetName(*pathInput_, WidgetName::DocumentSavePathInput);
    pathInput_->setClearButtonEnabled(true);
    pathInput_->setText(document_.path);
    pathInput_->setProperty("uiSettingsInput", true);
    pathLayout->addWidget(pathInput_, 1);

    auto *directoryButton = new ToolButton(ButtonName::OpenDirectory, this);
    setWidgetName(*directoryButton, WidgetName::DocumentSavePathDirectoryButton);
    directoryButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    directoryButton->setButtonStyle(ButtonVariant::Path);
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
    const QPointer<DocumentConfirmationPanel> self(this);
    const QPointer<QLineEdit> input(pathInput_);
    const QString selectedDirectory = QFileDialog::getExistingDirectory(this, TranslationManager::translatedText(TextId::SettingsSelectDirectory),
                                                                        currentDirectory, QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!self || !input || selectedDirectory.isEmpty()) {
        return;
    }

    QString fileName = QFileInfo(currentPath).fileName();
    if (fileName.isEmpty()) {
        fileName = document_.name;
    }
    pathInput_->setText(QDir(selectedDirectory).filePath(fileName));
}

void UI::DocumentConfirmationPanel::confirm() {
    if (confirmed_) {
        return;
    }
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
        promptLabel_->setText(TranslationManager::translatedText(TextId::DeleteDocumentConfirmationPrompt).arg(document_.name));
        updateDeletePanelSize();
        return;
    }

    const int horizontalInsets =
        Metrics::Window::FRAMELESS_PANEL_LAYOUT_INSET * 2 + Metrics::Dialogs::MODAL_PANEL_INSET_LEFT + Metrics::Dialogs::MODAL_PANEL_INSET_RIGHT;
    const int availableWidth = qMax(Metrics::Geometry::ZERO_SIZE, width() - horizontalInsets);
    const TextId promptId = operation_ == Operation::Download ? TextId::DownloadDocumentConfirmationPrompt : TextId::SaveDocumentConfirmationPrompt;
    const QString prompt = TranslationManager::translatedText(operation_ == Operation::SaveAs ? TextId::SaveFilePrompt : promptId);
    promptLabel_->setText(QFontMetrics(promptLabel_->font()).elidedText(prompt, Qt::ElideRight, availableWidth));
    promptLabel_->setToolTip(UI::Detail::plainToolTip(prompt));
    if (documentNameLabel_) {
        documentNameLabel_->setText(QFontMetrics(documentNameLabel_->font()).elidedText(document_.name, Qt::ElideMiddle, availableWidth));
        documentNameLabel_->setToolTip(UI::Detail::plainToolTip(document_.name));
    }
}

void UI::DocumentConfirmationPanel::updateDeletePanelSize() {
    promptLabel_->setMinimumWidth(Metrics::Geometry::ZERO_SIZE);
    promptLabel_->setMaximumWidth(Metrics::Dialogs::SAVE_DIALOG_WIDTH - Metrics::Dialogs::MODAL_PANEL_INSET_LEFT - Metrics::Dialogs::MODAL_PANEL_INSET_RIGHT);
    const int panelHeight = qMax(Metrics::Dialogs::DOCUMENT_DELETE_DIALOG_MINIMUM_HEIGHT, layout()->sizeHint().height());
    setFixedSize(Metrics::Dialogs::SAVE_DIALOG_WIDTH, panelHeight);
}
