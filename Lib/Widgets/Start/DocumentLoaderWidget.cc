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
#include <QPainter>
#include <QPaintEvent>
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

    projectSearchInput_ = new QLineEdit(this);
    setWidgetName(*projectSearchInput_, WidgetName::ProjectSearchInput);
    projectSearchInput_->setMinimumHeight(Metrics::DOCUMENT_LOADER_INPUT_HEIGHT);
    projectSearchInput_->setTextMargins(Metrics::ITEM_SPACING, Metrics::ZERO_INSET,
                                        Metrics::ITEM_SPACING, Metrics::ZERO_INSET);
    projectSearchInput_->setProperty("uiSettingsInput", true);
    projectSearchInput_->setClearButtonEnabled(true);
    TranslationManager::instance().registerPlaceholder(*projectSearchInput_, TextId::ProjectSearchPlaceholder);
    headerLayout->addWidget(projectSearchInput_, 1);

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
        emit createFileRequested(projectSearchInput_->text().trimmed());
    };
    connect(createButton, &QToolButton::clicked, this, requestCreation);
    connect(projectSearchInput_, &QLineEdit::returnPressed, this, requestCreation);
    contentLayout()->addLayout(headerLayout);

    auto *separator = new QFrame(this);
    setWidgetName(*separator, WidgetName::DocumentLoaderSeparator);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Plain);
    separator->setFixedHeight(Metrics::DOCUMENT_LOADER_SEPARATOR_HEIGHT);
    separator->setForegroundRole(QPalette::Midlight);
    contentLayout()->addWidget(separator);

    connect(projectSearchInput_, &QLineEdit::textChanged, this, &DocumentLoaderWidget::applyProjectFilter);

    documentStack_ = new QStackedWidget(this);
    setWidgetName(*documentStack_, WidgetName::DocumentList);

    emptyStateLabel_ = new QLabel(documentStack_);
    setWidgetName(*emptyStateLabel_, WidgetName::EmptyDocumentList);
    emptyStateLabel_->setAlignment(Qt::AlignCenter);
    emptyStateLabel_->setWordWrap(true);
    emptyStateLabel_->setForegroundRole(QPalette::PlaceholderText);
    TranslationManager::instance().registerLabel(*emptyStateLabel_, TextId::EmptyDocumentList);
    documentStack_->addWidget(emptyStateLabel_);

    noMatchingProjectsLabel_ = new QLabel(documentStack_);
    setWidgetName(*noMatchingProjectsLabel_, WidgetName::NoMatchingProjects);
    noMatchingProjectsLabel_->setAlignment(Qt::AlignCenter);
    noMatchingProjectsLabel_->setWordWrap(true);
    noMatchingProjectsLabel_->setForegroundRole(QPalette::PlaceholderText);
    TranslationManager::instance().registerLabel(*noMatchingProjectsLabel_, TextId::NoMatchingProjects);
    documentStack_->addWidget(noMatchingProjectsLabel_);

    documentScrollArea_ = new QScrollArea(documentStack_);
    setWidgetName(*documentScrollArea_, WidgetName::DocumentListScrollArea);
    documentScrollArea_->setProperty("uiDocumentListScrollArea", true);
    documentScrollArea_->setFrameShape(QFrame::NoFrame);
    documentScrollArea_->setLineWidth(Metrics::ZERO_SIZE);
    documentScrollArea_->setMidLineWidth(Metrics::ZERO_SIZE);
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

void UI::DocumentLoaderWidget::setDocuments(const QVector<DocumentFileInfo>& documents) {
    projectSearchInput_->clear();
#ifdef OURPAINT_WASM
    QHash<DocumentID, DocumentFileWidget *> previous;
#else
    QHash<QString, DocumentFileWidget *> previous;
#endif
    previous.swap(documentWidgets_);
    documentInfos_.clear();
    documentWidgets_.reserve(documents.size());
    documentInfos_.reserve(documents.size());
    int index = 0;
    for (const auto& document : documents) {
#ifdef OURPAINT_WASM
        if (document.id == 0 || documentWidgets_.contains(document.id)) {
            continue;
        }
        auto *row = previous.take(document.id);
#else
        if (document.path.isEmpty() || documentWidgets_.contains(document.path)) {
            continue;
        }
        auto *row = previous.take(document.path);
#endif
        if (!row) {
            row = createRow(document);
            documentsLayout_->insertWidget(index, row);
        } else {
            row->setDocumentName(document.name);
#ifndef OURPAINT_WASM
            row->setDocumentPath(document.path);
#endif
            auto *item = documentsLayout_->itemAt(index);
            if (!item || item->widget() != row) {
                documentsLayout_->removeWidget(row);
                documentsLayout_->insertWidget(index, row);
            }
        }
#ifdef OURPAINT_WASM
        documentWidgets_.insert(document.id, row);
        documentInfos_.insert(document.id, document);
#else
        documentWidgets_.insert(document.path, row);
        documentInfos_.insert(document.path, document);
#endif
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
    applyProjectFilter();
}

UI::DocumentFileWidget *UI::DocumentLoaderWidget::createRow(const DocumentFileInfo& document) {
    auto *row = new DocumentFileWidget(document, documentScrollArea_->widget());
#ifdef OURPAINT_WASM
    connect(row, &DocumentFileWidget::activated, this, [this, row, id = document.id]() {
#else
    connect(row, &DocumentFileWidget::activated, this, [this, row](const QString& path) {
#endif
        if (selectedDocumentWidget_) {
            selectedDocumentWidget_->setSelected(false);
        }
        selectedDocumentWidget_ = row;
        row->setSelected(true);
#ifdef OURPAINT_WASM
        emit documentOpenRequested(id);
#else
        emit documentOpenRequested(path);
#endif
    });
#ifndef OURPAINT_WASM
    connect(row, &DocumentFileWidget::deleteRequested, this, &DocumentLoaderWidget::documentDeleteRequested);
    connect(row, &DocumentFileWidget::renameRequested, this, &DocumentLoaderWidget::documentRenameRequested);
#endif
    return row;
}

#ifdef OURPAINT_WASM
void UI::DocumentLoaderWidget::renameDocument(const DocumentID documentId, const QString& newName) {
    if (auto *row = documentWidgets_.value(documentId)) {
        row->setDocumentName(newName);
        auto documentInfo = documentInfos_.value(documentId);
        documentInfo.name = newName;
        documentInfos_.insert(documentId, documentInfo);
        applyProjectFilter();
    }
}
#else
void UI::DocumentLoaderWidget::renameDocument(const QString& path, const QString& newName) {
    if (auto *row = documentWidgets_.value(path)) {
        row->setDocumentName(newName);
        auto documentInfo = documentInfos_.value(path);
        documentInfo.name = newName;
        documentInfos_.insert(path, documentInfo);
        applyProjectFilter();
    }
}
#endif

void UI::DocumentLoaderWidget::applyProjectFilter() {
    if (documentWidgets_.isEmpty()) {
        documentStack_->setCurrentWidget(emptyStateLabel_);
        return;
    }

    const QString query = projectSearchInput_->text().trimmed();
    bool hasVisibleProjects = false;
    for (auto it = documentWidgets_.cbegin(); it != documentWidgets_.cend(); ++it) {
        const DocumentFileInfo document = documentInfos_.value(it.key());
#ifdef OURPAINT_WASM
        const bool matches = query.isEmpty() || document.name.contains(query, Qt::CaseInsensitive);
#else
        const bool matches = query.isEmpty() || document.name.contains(query, Qt::CaseInsensitive) ||
                             document.path.contains(query, Qt::CaseInsensitive);
#endif
        it.value()->setVisible(matches);
        hasVisibleProjects = hasVisibleProjects || matches;
    }

    if (!hasVisibleProjects) {
        documentStack_->setCurrentWidget(noMatchingProjectsLabel_);
        return;
    }
    documentStack_->setCurrentWidget(documentScrollArea_);
}

void UI::DocumentLoaderWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (width() <= Metrics::ZERO_SIZE || height() <= Metrics::ZERO_SIZE) {
        return;
    }
    QPainter painter(this);
    painter.fillRect(QRect(width() - Metrics::ONE_PIXEL, Metrics::ZERO_INSET,
                           Metrics::ONE_PIXEL, height()), AppTheme::currentPalette().panelBorder);
}
