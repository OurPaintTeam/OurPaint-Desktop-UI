#include "DocumentFileWidget.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../Panels/DocumentConfirmationPanel.h"

#include <QEnterEvent>
#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QStackedWidget>
#include <QToolButton>
#include <QVBoxLayout>

UI::DocumentFileWidget::DocumentFileWidget(const DocumentInfo& document, QWidget *parent)
    : QWidget(parent), documentId_(document.id), documentName_(document.name) {
    setWidgetName(*this, WidgetName::DocumentFile);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setAutoFillBackground(false);

    auto *layout = new QHBoxLayout(this);
    layout->setContentsMargins(Metrics::DOCUMENT_FILE_INSET_LEFT, Metrics::DOCUMENT_FILE_INSET_TOP,
                               Metrics::DOCUMENT_FILE_INSET_RIGHT, Metrics::DOCUMENT_FILE_INSET_BOTTOM);
    layout->setSpacing(Metrics::ITEM_SPACING);

    auto *detailsLayout = new QVBoxLayout;
    detailsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                      Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    detailsLayout->setSpacing(Metrics::TOOLBAR_BUTTON_GAP);

    nameStack_ = new QStackedWidget(this);
    nameLabel_ = new QLabel(nameStack_);
    nameLabel_->setTextFormat(Qt::PlainText);
    nameLabel_->setText(document.name);
    setWidgetName(*nameLabel_, WidgetName::DocumentFileName);
    nameLabel_->setForegroundRole(QPalette::WindowText);
    nameLabel_->setWordWrap(true);

    nameEditor_ = new QLineEdit(nameStack_);
    setWidgetName(*nameEditor_, WidgetName::DocumentFileNameInput);
    nameEditor_->setFrame(false);
    nameEditor_->setAutoFillBackground(false);
    nameEditor_->setAttribute(Qt::WA_TranslucentBackground);
    nameEditor_->setAlignment(Qt::AlignLeft);
    nameEditor_->setProperty("uiTransparentControlFrame", true);
    nameEditor_->installEventFilter(this);
    nameStack_->addWidget(nameLabel_);
    nameStack_->addWidget(nameEditor_);
    nameStack_->setCurrentWidget(nameLabel_);

    pathLabel_ = new QLabel(this);
    pathLabel_->setTextFormat(Qt::PlainText);
    pathLabel_->setText(document.path);
    pathLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    setWidgetName(*pathLabel_, WidgetName::DocumentFilePath);
    pathLabel_->setForegroundRole(QPalette::PlaceholderText);
    pathLabel_->setWordWrap(true);

    detailsLayout->addWidget(nameStack_);
    detailsLayout->addWidget(pathLabel_);
    layout->addLayout(detailsLayout, 1);

    auto *actionsLayout = new QHBoxLayout;
    actionsLayout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                      Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    actionsLayout->setSpacing(Metrics::TOOLBAR_BUTTON_GAP);

    auto *editButton = new ToolButton(ButtonName::EditDocument, this);
    editButton->setFixedSize(Metrics::DOCUMENT_FILE_ACTION_BUTTON_SIZE,
                            Metrics::DOCUMENT_FILE_ACTION_BUTTON_SIZE);
    editButton->setIconSize(QSize(Metrics::DOCUMENT_FILE_ACTION_ICON_SIZE, Metrics::DOCUMENT_FILE_ACTION_ICON_SIZE));
    editButton->setFocusPolicy(Qt::NoFocus);
    actionsLayout->addWidget(editButton, 0, Qt::AlignTop);

    auto *deleteButton = new ToolButton(ButtonName::DeleteDocument, this);
    deleteButton->setFixedSize(Metrics::DOCUMENT_FILE_ACTION_BUTTON_SIZE,
                              Metrics::DOCUMENT_FILE_ACTION_BUTTON_SIZE);
    deleteButton->setIconSize(QSize(Metrics::DOCUMENT_FILE_ACTION_ICON_SIZE,
                                  Metrics::DOCUMENT_FILE_ACTION_ICON_SIZE));
    deleteButton->setFocusPolicy(Qt::NoFocus);
    actionsLayout->addWidget(deleteButton, 0, Qt::AlignTop);
    layout->addLayout(actionsLayout, 0);
    connect(editButton, &QToolButton::clicked, this, &DocumentFileWidget::beginNameEdit);
    connect(deleteButton, &QToolButton::clicked, this, &DocumentFileWidget::showDeleteConfirmation);
    connect(nameEditor_, &QLineEdit::returnPressed, this, &DocumentFileWidget::submitNameEdit);
}

UI::DocumentID UI::DocumentFileWidget::documentId() const {
    return documentId_;
}

void UI::DocumentFileWidget::setDocumentPath(const QString& path) {
    pathLabel_->setText(path);
}

void UI::DocumentFileWidget::setDocumentName(const QString& name) {
    if (documentName_ == name) {
        return;
    }
    if (deleteConfirmationPanel_) {
        deleteConfirmationPanel_->close();
    }
    documentName_ = name;
    nameLabel_->setText(name);
    if (!nameEditing_) {
        nameEditor_->setText(name);
    }
}

bool UI::DocumentFileWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == nameEditor_) {
        if (event->type() == QEvent::KeyPress) {
            auto *keyEvent = static_cast<QKeyEvent *>(event);
            if (keyEvent->key() == Qt::Key_Escape) {
                cancelNameEdit();
                keyEvent->accept();
                return true;
            }
        }
        if (event->type() == QEvent::FocusOut) {
            submitNameEdit();
        }
    }
    return QWidget::eventFilter(watched, event);
}

void UI::DocumentFileWidget::beginNameEdit() {
    if (nameEditing_) {
        nameEditor_->setFocus(Qt::MouseFocusReason);
        return;
    }
    nameEditing_ = true;
    nameEditor_->setText(documentName_);
    nameStack_->setCurrentWidget(nameEditor_);
    nameEditor_->setFocus(Qt::MouseFocusReason);
    nameEditor_->selectAll();
}

void UI::DocumentFileWidget::submitNameEdit() {
    if (!nameEditing_) {
        return;
    }
    const QString requestedName = nameEditor_->text();
    nameEditing_ = false;
    nameStack_->setCurrentWidget(nameLabel_);
    emit renameRequested(documentId_, requestedName);
}

void UI::DocumentFileWidget::cancelNameEdit() {
    nameEditing_ = false;
    nameEditor_->setText(documentName_);
    nameStack_->setCurrentWidget(nameLabel_);
}

void UI::DocumentFileWidget::showDeleteConfirmation() {
    if (!deleteConfirmationPanel_ || !deleteConfirmationPanel_->isVisible()) {
        deleteConfirmationPanel_ = new DocumentConfirmationPanel(
            DocumentConfirmationPanel::Operation::Delete, {.id = documentId_, .path = {}, .name = documentName_}, this);
        connect(deleteConfirmationPanel_, &DocumentConfirmationPanel::confirmed,
                this, &DocumentFileWidget::deleteRequested);
    }
    deleteConfirmationPanel_->present();
}

void UI::DocumentFileWidget::setSelected(const bool selected) {
    if (selected_ != selected) {
        selected_ = selected;
        update();
    }
}

void UI::DocumentFileWidget::enterEvent(QEnterEvent *event) {
    hovered_ = true;
    update();
    QWidget::enterEvent(event);
}

void UI::DocumentFileWidget::leaveEvent(QEvent *event) {
    hovered_ = false;
    update();
    QWidget::leaveEvent(event);
}

void UI::DocumentFileWidget::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit activated(documentId_);
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void UI::DocumentFileWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (!hovered_ && !selected_) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(selected_ ? AppTheme::currentPalette().surfaceSelected
                               : AppTheme::currentPalette().surfaceHover);
    painter.drawRoundedRect(rect().adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                            -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL), Metrics::BUTTON_RADIUS, Metrics::BUTTON_RADIUS);
}
