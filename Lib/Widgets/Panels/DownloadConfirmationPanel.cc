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

    if (auto *button = addButtons(all ? TextId::FileDownloadAll : TextId::FileDownload,
                                  TextId::ParameterCancel)) {
        connect(button, &QPushButton::clicked, this, [this]() {
            close();
            emit confirmed();
        });
    }
}
