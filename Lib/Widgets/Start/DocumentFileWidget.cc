#include "DocumentFileWidget.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#ifndef OURPAINT_WASM
#include "../../Controls/ButtonName.h"
#include "../../Controls/ToolButton.h"
#include "../Panels/DocumentConfirmationPanel.h"

#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QStackedWidget>
#include <QToolButton>
#endif

#include <QEnterEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPaintEvent>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QVBoxLayout>

namespace UI {
    class ElidedLabel final : public QLabel {
    public:
        explicit ElidedLabel(QWidget *parent = nullptr) : QLabel(parent) {
            setTextFormat(Qt::PlainText);
            setMinimumWidth(Metrics::ZERO_SIZE);
            setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
        }

        void setFullText(const QString& text) {
            fullText_ = text;
            setToolTip(fullText_);
            updateElision();
        }

    protected:
        void resizeEvent(QResizeEvent *event) override {
            QLabel::resizeEvent(event);
            updateElision();
        }

    private:
        void updateElision() {
            setText(fontMetrics().elidedText(fullText_, Qt::ElideMiddle, contentsRect().width()));
        }

        QString fullText_;
    };
}

UI::DocumentFileWidget::DocumentFileWidget(const DocumentFileInfo& document, QWidget *parent)
#ifdef OURPAINT_WASM
    : QWidget(parent), documentName_(document.name) {
#else
    : QWidget(parent), documentPath_(document.path), documentName_(document.name) {
#endif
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

#ifdef OURPAINT_WASM
    nameLabel_ = new ElidedLabel(this);
#else
    nameStack_ = new QStackedWidget(this);
    nameLabel_ = new ElidedLabel(nameStack_);
#endif
    static_cast<ElidedLabel *>(nameLabel_)->setFullText(document.name);
    setWidgetName(*nameLabel_, WidgetName::DocumentFileName);
    nameLabel_->setForegroundRole(QPalette::WindowText);

#ifndef OURPAINT_WASM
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
#endif

#ifndef OURPAINT_WASM
    pathLabel_ = new ElidedLabel(this);
    static_cast<ElidedLabel *>(pathLabel_)->setFullText(document.path);
    pathLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    setWidgetName(*pathLabel_, WidgetName::DocumentFilePath);
    pathLabel_->setForegroundRole(QPalette::PlaceholderText);
#endif

#ifdef OURPAINT_WASM
    detailsLayout->addWidget(nameLabel_);
#else
    detailsLayout->addWidget(nameStack_);
#endif
#ifndef OURPAINT_WASM
    detailsLayout->addWidget(pathLabel_);
#endif
    layout->addLayout(detailsLayout, 1);

#ifndef OURPAINT_WASM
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
#endif
}

#ifndef OURPAINT_WASM
void UI::DocumentFileWidget::setDocumentPath(const QString& path) {
    documentPath_ = path;
    static_cast<ElidedLabel *>(pathLabel_)->setFullText(path);
}
#endif

void UI::DocumentFileWidget::setDocumentName(const QString& name) {
    if (documentName_ == name) {
        return;
    }
#ifndef OURPAINT_WASM
    if (deleteConfirmationPanel_) {
        deleteConfirmationPanel_->close();
    }
#endif
    documentName_ = name;
    static_cast<ElidedLabel *>(nameLabel_)->setFullText(name);
#ifndef OURPAINT_WASM
    if (!nameEditing_) {
        nameEditor_->setText(name);
    }
#endif
}

#ifndef OURPAINT_WASM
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
    emit renameRequested(documentPath_, requestedName);
}

void UI::DocumentFileWidget::cancelNameEdit() {
    nameEditing_ = false;
    nameEditor_->setText(documentName_);
    nameStack_->setCurrentWidget(nameLabel_);
}

void UI::DocumentFileWidget::showDeleteConfirmation() {
    if (!deleteConfirmationPanel_ || !deleteConfirmationPanel_->isVisible()) {
        deleteConfirmationPanel_ = new DocumentConfirmationPanel(
            DocumentConfirmationPanel::Operation::Delete,
            {.id = 0, .path = documentPath_, .name = documentName_}, this);
        connect(deleteConfirmationPanel_, &DocumentConfirmationPanel::confirmed,
                this, [this](const DocumentID, const QString& path) {
            emit deleteRequested(path);
        });
    }
    deleteConfirmationPanel_->present();
}

#endif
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
#ifdef OURPAINT_WASM
        emit activated();
#else
        emit activated(documentPath_);
#endif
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
