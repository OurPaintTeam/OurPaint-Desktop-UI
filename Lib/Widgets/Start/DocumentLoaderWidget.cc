#include "DocumentLoaderWidget.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPaintEvent>
#include <QPainter>
#include <QPalette>
#include <QScrollBar>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/StartPageMetrics.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"
#include "../Panels/DocumentConfirmationPanel.h"
#include "ProjectListModel.h"
#include "ProjectListView.h"

UI::DocumentLoaderWidget::DocumentLoaderWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::PanelBackground, parent) {
    setWidgetName(*this, WidgetName::DocumentLoader);
    contentLayout()->setContentsMargins(Metrics::StartPage::DOCUMENT_LOADER_INSET, Metrics::StartPage::DOCUMENT_LOADER_INSET,
                                        Metrics::StartPage::DOCUMENT_LOADER_INSET, Metrics::StartPage::DOCUMENT_LOADER_INSET);
    contentLayout()->setSpacing(Metrics::Geometry::ITEM_SPACING);

    auto *title = new QLabel(this);
    setWidgetName(*title, WidgetName::RecentProjectsTitle);
    title->setFont(AppTheme::font(TypographyRole::SectionTitle));
    title->setContentsMargins(Metrics::StartPage::DOCUMENT_LOADER_TITLE_LEFT_INSET, Metrics::StartPage::DOCUMENT_LOADER_TITLE_TOP_INSET,
                              Metrics::Geometry::ZERO_INSET, Metrics::StartPage::DOCUMENT_LOADER_TITLE_BOTTOM_INSET);
    TranslationManager::instance().registerLabel(*title, TextId::RecentProjects);
    contentLayout()->addWidget(title);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                     Metrics::Geometry::ZERO_INSET);
    headerLayout->setSpacing(Metrics::Geometry::ITEM_SPACING);

    projectSearchInput_ = new QLineEdit(this);
    setWidgetName(*projectSearchInput_, WidgetName::ProjectSearchInput);
    projectSearchInput_->setMinimumHeight(Metrics::StartPage::DOCUMENT_LOADER_INPUT_HEIGHT);
    projectSearchInput_->setTextMargins(Metrics::Geometry::ITEM_SPACING, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ITEM_SPACING,
                                        Metrics::Geometry::ZERO_INSET);
    projectSearchInput_->setProperty("uiSettingsInput", true);
    projectSearchInput_->setClearButtonEnabled(true);
    TranslationManager::instance().registerPlaceholder(*projectSearchInput_, TextId::ProjectSearchPlaceholder);
    headerLayout->addWidget(projectSearchInput_, 1);

    auto *openDirectoryButton = new ToolButton(ButtonName::OpenDirectory, this);
    openDirectoryButton->setFixedSize(Metrics::StartPage::DOCUMENT_LOADER_BUTTON_SIZE, Metrics::StartPage::DOCUMENT_LOADER_BUTTON_SIZE);
    openDirectoryButton->setIconSize(QSize(Metrics::StartPage::DOCUMENT_LOADER_BUTTON_ICON_SIZE, Metrics::StartPage::DOCUMENT_LOADER_BUTTON_ICON_SIZE));
    openDirectoryButton->setFocusPolicy(Qt::NoFocus);
    headerLayout->addWidget(openDirectoryButton);
    connect(openDirectoryButton, &QToolButton::clicked, this, &DocumentLoaderWidget::openDocumentFileRequested);

    auto *createButton = new ToolButton(ButtonName::CreateDocument, this);
    createButton->setFixedSize(Metrics::StartPage::DOCUMENT_LOADER_BUTTON_SIZE, Metrics::StartPage::DOCUMENT_LOADER_BUTTON_SIZE);
    createButton->setIconSize(QSize(Metrics::StartPage::DOCUMENT_LOADER_BUTTON_ICON_SIZE, Metrics::StartPage::DOCUMENT_LOADER_BUTTON_ICON_SIZE));
    createButton->setFocusPolicy(Qt::NoFocus);
    headerLayout->addWidget(createButton);
    const auto requestCreation = [this]() { emit createFileRequested(projectSearchInput_->text().trimmed()); };
    connect(createButton, &QToolButton::clicked, this, requestCreation);
    connect(projectSearchInput_, &QLineEdit::returnPressed, this, requestCreation);
    contentLayout()->addLayout(headerLayout);

    auto *separator = new QFrame(this);
    setWidgetName(*separator, WidgetName::DocumentLoaderSeparator);
    separator->setFrameShape(QFrame::HLine);
    separator->setFrameShadow(QFrame::Plain);
    separator->setFixedHeight(Metrics::StartPage::DOCUMENT_LOADER_SEPARATOR_HEIGHT);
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

    documentScrollArea_ = new Detail::ProjectListView(documentStack_);
    setWidgetName(*documentScrollArea_, WidgetName::DocumentListScrollArea);
    documentScrollArea_->setProperty("uiDocumentListScrollArea", true);
    documentScrollArea_->setProperty("uiStartPageDocumentListScrollArea", true);
    documentScrollArea_->setFrameShape(QFrame::Box);
    documentScrollArea_->setLineWidth(Metrics::Geometry::ONE_PIXEL);
    documentScrollArea_->setMidLineWidth(Metrics::Geometry::ZERO_SIZE);
    documentScrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    documentScrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    documentScrollArea_->setBackgroundRole(QPalette::Base);
    documentScrollArea_->setAutoFillBackground(true);
    setWidgetName(*documentScrollArea_->viewport(), WidgetName::DocumentListViewport);
    documentScrollArea_->viewport()->setBackgroundRole(QPalette::Base);
    documentScrollArea_->viewport()->setAutoFillBackground(true);
    auto *scrollBar = documentScrollArea_->verticalScrollBar();
    setWidgetName(*scrollBar, WidgetName::DocumentListScrollBar);
    scrollBar->setProperty("uiDocumentListScrollBar", true);
    scrollBar->updateGeometry();
    scrollBar->update();

    projects_ = new Detail::ProjectListModel(this);
    documentScrollArea_->setModel(projects_);
    connect(projects_, &Detail::ProjectListModel::renameRequested, this, &DocumentLoaderWidget::documentRenameRequested);
    connect(documentScrollArea_, &Detail::ProjectListView::openRequested, this, &DocumentLoaderWidget::documentOpenRequested);
    connect(documentScrollArea_, &Detail::ProjectListView::deleteRequested, this, &DocumentLoaderWidget::confirmDeletion);
    connect(documentScrollArea_, &Detail::ProjectListView::downloadRequested, this, &DocumentLoaderWidget::documentDownloadRequested);
    connect(projects_, &QAbstractItemModel::modelAboutToBeReset, this, [this] {
        const auto current = documentScrollArea_->currentIndex();
        if (current.isValid()) {
            selectedPath_ = current.data(Detail::ProjectListModel::Path).toString();
        }
        scrollPosition_ = documentScrollArea_->verticalScrollBar()->value();
    });
    connect(projects_, &QAbstractItemModel::modelReset, this, &DocumentLoaderWidget::restoreView);
    documentStack_->addWidget(documentScrollArea_);
    contentLayout()->addWidget(documentStack_, 1);
    documentStack_->setCurrentWidget(emptyStateLabel_);
}

void UI::DocumentLoaderWidget::setDocuments(const QVector<DocumentFileInfo> &documents) { projects_->replace(documents); }

void UI::DocumentLoaderWidget::renameDocument(const QString &path, const QString &newName) { projects_->rename(path, newName); }

void UI::DocumentLoaderWidget::applyProjectFilter() { projects_->filter(projectSearchInput_->text()); }

void UI::DocumentLoaderWidget::restoreView() {
    if (!projects_->contains(selectedPath_)) {
        selectedPath_.clear();
    }
    const auto index = projects_->indexForPath(selectedPath_);
    if (projects_->rowCount() == 0) {
        documentStack_->setCurrentWidget(projects_->empty() ? emptyStateLabel_ : noMatchingProjectsLabel_);
        return;
    }
    documentStack_->setCurrentWidget(documentScrollArea_);
    documentScrollArea_->setCurrentIndex(index);
    documentScrollArea_->doItemsLayout();
    documentScrollArea_->verticalScrollBar()->setValue(scrollPosition_);
}

void UI::DocumentLoaderWidget::confirmDeletion(const QString &path, const QString &name) {
    if (deletePanel_ && deletePanel_->isVisible()) {
        deletePanel_->present();
        return;
    }
    auto *panel = new DocumentConfirmationPanel(DocumentConfirmationPanel::Operation::Delete, DocumentInfo{0, path, name}, this);
    deletePanel_ = panel;
    connect(projects_, &QAbstractItemModel::modelAboutToBeReset, panel, &QWidget::close);
    connect(panel, &DocumentConfirmationPanel::confirmed, this, [this](DocumentID, const QString &target) {
        if (projects_->contains(target)) {
            emit documentDeleteRequested(target);
        }
    });
    panel->present();
}

void UI::DocumentLoaderWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (width() <= Metrics::Geometry::ZERO_SIZE || height() <= Metrics::Geometry::ZERO_SIZE) {
        return;
    }
    QPainter painter(this);
    painter.fillRect(QRect(width() - Metrics::Geometry::ONE_PIXEL, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ONE_PIXEL, height()),
                     AppTheme::currentPalette().panelBorder);
}
