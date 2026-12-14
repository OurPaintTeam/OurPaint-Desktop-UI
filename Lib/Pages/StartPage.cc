#include "StartPage.h"

#include "../Appearance/Metrics.h"
#include "../Actions/ActionSystem.h"
#include "../Controls/WidgetName.h"
#include "../Windows/Chrome/TopBarStart.h"
#include "../Widgets/Start/WelcomeWidget.h"
#include "../Widgets/Start/DocumentLoaderWidget.h"

#include <QHBoxLayout>

UI::StartPage::StartPage(ActionSystem& actions, QWidget *parent) : BasePage(WidgetName::StartPage, parent) {
    setWindowTitleBar(new TopBarStart(this));

    QWidget *pageContent = centerLayout()->parentWidget();
    auto *panels = new QHBoxLayout;
    panels->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                               Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    panels->setSpacing(Metrics::ZERO_SPACING);
    centerLayout()->addLayout(panels);

    auto *documentLoaderLayout = new QVBoxLayout;
    documentLoaderLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                             Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    panels->addLayout(documentLoaderLayout, Metrics::START_PAGE_LOADER_STRETCH);
    documentLoader_ = new DocumentLoaderWidget(pageContent);
    documentLoaderLayout->addWidget(documentLoader_);
    connect(documentLoader_, &DocumentLoaderWidget::documentSelected, &actions, [&actions](const DocumentID id) {
        actions.dispatch({ActionId::SelectDocument, id});
    });
    connect(documentLoader_, &DocumentLoaderWidget::openDocumentFileRequested, &actions, [&actions] {
        actions.dispatch({ActionId::OpenDocumentFile, {}});
    });
    connect(documentLoader_, &DocumentLoaderWidget::createFileRequested, &actions, [&actions](const QString& name) {
        actions.dispatch({ActionId::CreateDocument, name.isEmpty() ? ActionPayload{} : ActionPayload{name}});
    });
    connect(documentLoader_, &DocumentLoaderWidget::documentDeleteRequested, &actions, [&actions](const DocumentID id) {
        actions.dispatch({ActionId::DeleteDocument, id});
    });
    connect(documentLoader_, &DocumentLoaderWidget::documentRenameRequested, &actions,
            [&actions](const DocumentID id, const QString& name) {
                actions.dispatch({ActionId::RenameDocument, DocumentRenamePayload{id, name}});
            });

    auto *welcomeLayout = new QVBoxLayout;
    welcomeLayout->setContentsMargins(Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET);
    panels->addLayout(welcomeLayout, Metrics::START_PAGE_WELCOME_STRETCH);
    welcomeLayout->addWidget(new WelcomeWidget(actions, pageContent));
}

void UI::StartPage::setDocuments(const QVector<DocumentInfo>& documents) {
    documentLoader_->setDocuments(documents);
}

void UI::StartPage::renameDocument(const DocumentID documentId, const QString& newName) {
    documentLoader_->renameDocument(documentId, newName);
}
