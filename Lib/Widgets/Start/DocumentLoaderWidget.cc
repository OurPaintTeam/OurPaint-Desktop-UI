#include "DocumentLoaderWidget.h"

#include "../../Appearance/Metrics.h"

#include "DocumentFileWidget.h"
#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

UI::DocumentLoaderWidget::DocumentLoaderWidget(QWidget *parent)
    : ThemePanelWidget(ThemeColorRole::PanelBackground, parent) {
    setWidgetName(*this, WidgetName::DocumentLoader);
    contentLayout()->setContentsMargins(Metrics::DOCUMENT_LOADER_INSET, Metrics::DOCUMENT_LOADER_INSET,
                                       Metrics::DOCUMENT_LOADER_INSET, Metrics::DOCUMENT_LOADER_INSET);
    contentLayout()->setSpacing(Metrics::ITEM_SPACING);

    auto *title = new QLabel(this);
    setWidgetName(*title, WidgetName::RecentProjectsTitle);
    title->setFont(AppTheme::font(TypographyRole::SectionTitle));
    title->setContentsMargins(Metrics::DOCUMENT_LOADER_TITLE_LEFT_INSET,
                              Metrics::DOCUMENT_LOADER_TITLE_TOP_INSET, Metrics::ZERO_INSET,
                              Metrics::DOCUMENT_LOADER_TITLE_BOTTOM_INSET);
    TranslationManager::instance().registerLabel(*title, TextId::RecentProjects);
    contentLayout()->addWidget(title);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                    Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    headerLayout->setSpacing(Metrics::ITEM_SPACING);

    nameInput_ = new QLineEdit(this);
    setWidgetName(*nameInput_, WidgetName::DocumentNameInput);
    nameInput_->setMinimumHeight(Metrics::DOCUMENT_LOADER_INPUT_HEIGHT);
    nameInput_->setTextMargins(Metrics::ITEM_SPACING, Metrics::ZERO_INSET,
                               Metrics::ITEM_SPACING, Metrics::ZERO_INSET);
    nameInput_->setProperty("uiSettingsInput", true);
    TranslationManager::instance().registerPlaceholder(*nameInput_, TextId::DocumentNamePlaceholder);
    headerLayout->addWidget(nameInput_, 1);

    auto *openDirectoryButton = new ToolButton(ButtonName::OpenDirectory, this);
    openDirectoryButton->setFixedSize(Metrics::DOCUMENT_LOADER_BUTTON_SIZE,
                                      Metrics::DOCUMENT_LOADER_BUTTON_SIZE);
    openDirectoryButton->setIconSize(QSize(Metrics::DOCUMENT_LOADER_BUTTON_ICON_SIZE,
                                  Metrics::DOCUMENT_LOADER_BUTTON_ICON_SIZE));
    openDirectoryButton->setFocusPolicy(Qt::NoFocus);
    headerLayout->addWidget(openDirectoryButton);
    connect(openDirectoryButton, &QToolButton::clicked, this, &DocumentLoaderWidget::openDocumentFileRequested);

    auto *createButton = new ToolButton(ButtonName::CreateDocument, this);
    createButton->setFixedSize(Metrics::DOCUMENT_LOADER_BUTTON_SIZE,
                               Metrics::DOCUMENT_LOADER_BUTTON_SIZE);
    createButton->setIconSize(QSize(Metrics::DOCUMENT_LOADER_BUTTON_ICON_SIZE,
                                 Metrics::DOCUMENT_LOADER_BUTTON_ICON_SIZE));
    createButton->setFocusPolicy(Qt::NoFocus);
    headerLayout->addWidget(createButton);
    const auto requestCreation = [this]() {
        emit createFileRequested(nameInput_->text().trimmed());
    };
    connect(createButton, &QToolButton::clicked, this, requestCreation);
    connect(nameInput_, &QLineEdit::returnPressed, this, requestCreation);
    contentLayout()->addLayout(headerLayout);

    auto *separator = new QFrame(this);
    setWidgetName(*separator, WidgetName::DocumentLoaderSeparator);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Plain);
    separator->setFixedHeight(Metrics::DOCUMENT_LOADER_SEPARATOR_HEIGHT);
    separator->setForegroundRole(QPalette::Midlight);
    contentLayout()->addWidget(separator);

    documentStack_ = new QStackedWidget(this);
    setWidgetName(*documentStack_, WidgetName::DocumentList);

    emptyStateLabel_ = new QLabel(documentStack_);
    setWidgetName(*emptyStateLabel_, WidgetName::EmptyDocumentList);
    emptyStateLabel_->setAlignment(Qt::AlignCenter);
    emptyStateLabel_->setWordWrap(true);
    emptyStateLabel_->setForegroundRole(QPalette::PlaceholderText);
    TranslationManager::instance().registerLabel(*emptyStateLabel_, TextId::EmptyDocumentList);
    documentStack_->addWidget(emptyStateLabel_);

    documentScrollArea_ = new QScrollArea(documentStack_);
    setWidgetName(*documentScrollArea_, WidgetName::DocumentListScrollArea);
    documentScrollArea_->setFrameShape(QFrame::NoFrame);
    documentScrollArea_->setWidgetResizable(true);
    documentScrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    documentScrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    documentScrollArea_->setBackgroundRole(QPalette::Window);
    documentScrollArea_->setAutoFillBackground(true);
    setWidgetName(*documentScrollArea_->viewport(), WidgetName::DocumentListViewport);
    documentScrollArea_->viewport()->setBackgroundRole(QPalette::Window);
    documentScrollArea_->viewport()->setAutoFillBackground(true);
    auto *scrollBar = documentScrollArea_->verticalScrollBar();
    setWidgetName(*scrollBar, WidgetName::DocumentListScrollBar);
    scrollBar->setProperty("uiDocumentListScrollBar", true);
    scrollBar->updateGeometry();
    scrollBar->update();

    auto *documentList = new QWidget(documentScrollArea_);
    documentList->setBackgroundRole(QPalette::Window);
    documentsLayout_ = new QVBoxLayout(documentList);
    documentsLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                         Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    documentsLayout_->setSpacing(Metrics::ITEM_SPACING);
    documentsLayout_->addStretch(1);
    documentScrollArea_->setWidget(documentList);
    documentList->setAutoFillBackground(true);
    documentStack_->addWidget(documentScrollArea_);

    contentLayout()->addWidget(documentStack_, 1);
    documentStack_->setCurrentWidget(emptyStateLabel_);
}

void UI::DocumentLoaderWidget::setDocuments(const QVector<DocumentInfo>& documents) {
    nameInput_->clear();
    QHash<DocumentID, DocumentFileWidget *> previous;
    previous.swap(documentWidgets_);
    documentWidgets_.reserve(documents.size());
    int index = 0;
    for (const auto& document : documents) {
        if (document.id == 0 || documentWidgets_.contains(document.id)) {
            continue;
        }
        auto *row = previous.take(document.id);
        if (!row) {
            row = createRow(document);
            documentsLayout_->insertWidget(index, row);
        } else {
            row->setDocumentName(document.name);
            row->setDocumentPath(document.path);
            auto *item = documentsLayout_->itemAt(index);
            if (!item || item->widget() != row) {
                documentsLayout_->removeWidget(row);
                documentsLayout_->insertWidget(index, row);
            }
        }
        documentWidgets_.insert(document.id, row);
        ++index;
    }
    for (auto *row : previous) {
        if (row == selectedDocumentWidget_) {
            selectedDocumentWidget_ = nullptr;
        }
        row->disconnect(this);
        documentsLayout_->removeWidget(row);
        row->hide();
        row->deleteLater();
    }
    documentStack_->setCurrentWidget(documentWidgets_.isEmpty() ? static_cast<QWidget *>(emptyStateLabel_)
                                                                : static_cast<QWidget *>(documentScrollArea_));
}

UI::DocumentFileWidget *UI::DocumentLoaderWidget::createRow(const DocumentInfo& document) {
    auto *row = new DocumentFileWidget(document, documentScrollArea_->widget());
    connect(row, &DocumentFileWidget::activated, this, [this, row](const DocumentID id) {
        if (selectedDocumentWidget_) {
            selectedDocumentWidget_->setSelected(false);
        }
        selectedDocumentWidget_ = row;
        row->setSelected(true);
        emit documentSelected(id);
    });
    connect(row, &DocumentFileWidget::deleteRequested, this, &DocumentLoaderWidget::documentDeleteRequested);
    connect(row, &DocumentFileWidget::renameRequested, this, &DocumentLoaderWidget::documentRenameRequested);
    return row;
}

void UI::DocumentLoaderWidget::renameDocument(const DocumentID documentId, const QString& newName) {
    if (auto *row = documentWidgets_.value(documentId)) {
        row->setDocumentName(newName);
    }
}
