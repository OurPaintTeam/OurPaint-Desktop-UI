#include "DownloadConfirmationPanel.h"

#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QLabel>
#include <QLayout>
#include <QPushButton>

UI::DownloadConfirmationPanel::DownloadConfirmationPanel(const bool all, QWidget *parent)
    : ModalPanel(all ? TextId::FileDownloadAll : TextId::FileDownload,
                 QSize(Metrics::DOWNLOAD_CONFIRMATION_WIDTH,
                       Metrics::DOWNLOAD_CONFIRMATION_HEIGHT), parent) {
    setWidgetName(*this, WidgetName::DownloadConfirmationPanel);

    auto *prompt = new QLabel(this);
    setWidgetName(*prompt, WidgetName::DownloadConfirmationPrompt);
    prompt->setWordWrap(true);
    prompt->setTextFormat(Qt::PlainText);
    TranslationManager::instance().registerLabel(
        *prompt, all ? TextId::DownloadAllDocumentsPrompt : TextId::DownloadDocumentPrompt);
    centralLayout()->addWidget(prompt);

    const auto buttons = addButtonRow(
        {TextId::ConfirmYes, TextId::ConfirmNo, TextId::ParameterCancel},
        {QStringLiteral("ui.dialog.accept"), QStringLiteral("ui.dialog.reject"),
         QStringLiteral("ui.dialog.cancel")});
    if (buttons.size() == 3) {
        connect(buttons.at(1), &QPushButton::clicked, this, &QWidget::close);
        connect(buttons.at(2), &QPushButton::clicked, this, &QWidget::close);
        connect(buttons.at(0), &QPushButton::clicked, this, [this]() {
            close();
            emit confirmed();
        });
    }
}
