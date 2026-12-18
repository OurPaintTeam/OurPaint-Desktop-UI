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

    documentLoader_ = new DocumentLoaderWidget(pageContent);
    documentLoader_->setFixedWidth(Metrics::START_PAGE_DOCUMENT_LOADER_WIDTH);
    panels->addWidget(documentLoader_);
#ifdef OURPAINT_WASM
    connect(documentLoader_, &DocumentLoaderWidget::documentOpenRequested, &actions,
            [&actions](const DocumentID documentId) {
        actions.dispatch({ActionId::SelectDocument, documentId});
    });
#else
    connect(documentLoader_, &DocumentLoaderWidget::documentOpenRequested, &actions,
            [&actions](const QString& path) {
        actions.dispatch({ActionId::OpenDocumentFile, path});
    });
#endif
    connect(documentLoader_, &DocumentLoaderWidget::openDocumentFileRequested, &actions, [&actions] {
        actions.dispatch({ActionId::OpenDocumentFile, {}});
    });
    connect(documentLoader_, &DocumentLoaderWidget::createFileRequested, &actions, [&actions](const QString& name) {
        actions.dispatch({ActionId::CreateDocument, name.isEmpty() ? ActionPayload{} : ActionPayload{name}});
    });
#ifndef OURPAINT_WASM
    connect(documentLoader_, &DocumentLoaderWidget::documentDeleteRequested, &actions,
            [&actions](const QString& path) {
        actions.dispatch({ActionId::DeleteDocument, path});
    });
    connect(documentLoader_, &DocumentLoaderWidget::documentRenameRequested, &actions,
            [&actions](const QString& path, const QString& name) {
                actions.dispatch({ActionId::RenameDocument, DocumentRenameByPathPayload{path, name}});
            });
#endif

    auto *welcomeLayout = new QVBoxLayout;
    welcomeLayout->setContentsMargins(Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET,
                                      Metrics::START_PAGE_WELCOME_INSET);
    panels->addLayout(welcomeLayout, 1);
    welcomeLayout->addWidget(new WelcomeWidget(pageContent));
}

void UI::StartPage::setDocuments(const QVector<DocumentFileInfo>& documents) {
    documentLoader_->setDocuments(documents);
}

#ifdef OURPAINT_WASM
void UI::StartPage::renameDocument(const DocumentID documentId, const QString& newName) {
    documentLoader_->renameDocument(documentId, newName);
}
#else
void UI::StartPage::renameDocument(const QString& path, const QString& newName) {
    documentLoader_->renameDocument(path, newName);
}
#endif
