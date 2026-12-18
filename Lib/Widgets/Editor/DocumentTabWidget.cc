#include "DocumentTabWidget.h"

#include "RenameTabLineEdit.h"
#include "../../Appearance/Metrics.h"
#include "../../Appearance/AppTheme.h"
#include "../../Controls/WidgetName.h"
#include "../../Controls/ToolButton.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"
#include "../../Resources/ResourceInitializer.h"

#include <QEnterEvent>
#include <QApplication>
#include <QContextMenuEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStackedWidget>
#include <QToolButton>

#include <functional>
#include <utility>

namespace {
    class DocumentTabNameButton final : public QPushButton {
    public:
        using QPushButton::QPushButton;

        void setDoubleClickHandler(std::function<void()> handler) {
            doubleClickHandler_ = std::move(handler);
        }

        void setDragHandlers(std::function<void(const QPoint&, bool, bool)> moveHandler,
                             std::function<void(const QPoint&, bool)> finishHandler) {
            dragMoveHandler_ = std::move(moveHandler);
            dragFinishHandler_ = std::move(finishHandler);
        }

        void setContextMenuHandler(std::function<void(const QPoint&)> handler) {
            contextMenuHandler_ = std::move(handler);
        }

    protected:
        void mousePressEvent(QMouseEvent *event) override {
            if (event->button() == Qt::LeftButton) {
                pressGlobalPosition_ = event->globalPosition().toPoint();
                dragging_ = false;
                detached_ = false;
            }
            QPushButton::mousePressEvent(event);
        }

        void mouseMoveEvent(QMouseEvent *event) override {
            if ((event->buttons() & Qt::LeftButton) && updateDrag(event->globalPosition().toPoint())) {
                event->accept();
                return;
            }
            QPushButton::mouseMoveEvent(event);
        }

        void mouseReleaseEvent(QMouseEvent *event) override {
            const QPoint position = event->globalPosition().toPoint();
            if (event->button() == Qt::LeftButton && updateDrag(position)) {
                const bool detached = detached_;
                dragging_ = false;
                detached_ = false;
                setDown(false);
                event->accept();
                if (dragFinishHandler_) {
                    dragFinishHandler_(position, detached);
                }
                return;
            }
            QPushButton::mouseReleaseEvent(event);
        }

        void enterEvent(QEnterEvent *event) override {
            QPushButton::enterEvent(event);
            setProperty("uiTabHovered", true);
            update();
        }

        void leaveEvent(QEvent *event) override {
            QPushButton::leaveEvent(event);
            setProperty("uiTabHovered", false);
            update();
        }

        void mouseDoubleClickEvent(QMouseEvent *event) override {
            if (event->button() == Qt::LeftButton && doubleClickHandler_) {
                doubleClickHandler_();
                event->accept();
                return;
            }
            QPushButton::mouseDoubleClickEvent(event);
        }

        void contextMenuEvent(QContextMenuEvent *event) override {
            if (contextMenuHandler_) {
                contextMenuHandler_(event->globalPos());
                event->accept();
                return;
            }
            QPushButton::contextMenuEvent(event);
        }

    private:
        bool updateDrag(const QPoint& position) {
            const QPoint delta = position - pressGlobalPosition_;
#ifndef OURPAINT_WASM
            const bool detach = qAbs(delta.y()) >= UI::Metrics::DOCUMENT_TAB_DETACH_VERTICAL_THRESHOLD;
#else
            constexpr bool detach = false;
#endif
            if (!dragging_ && !detach && qAbs(delta.x()) < QApplication::startDragDistance()) {
                return false;
            }
            const bool started = !dragging_;
            dragging_ = true;
            detached_ = detached_ || detach;
            if (dragMoveHandler_) {
                dragMoveHandler_(position, started, detached_);
            }
            return true;
        }

        std::function<void()> doubleClickHandler_;
        std::function<void(const QPoint&)> contextMenuHandler_;
        std::function<void(const QPoint&, bool, bool)> dragMoveHandler_;
        std::function<void(const QPoint&, bool)> dragFinishHandler_;
        QPoint pressGlobalPosition_;
        bool dragging_{false};
        bool detached_{false};
    };
}

UI::DocumentTabWidget::DocumentTabWidget(const DocumentInfo& document, QWidget *parent)
    : QWidget(parent), document_(document) {
    initializeResources();
    setWidgetName(*this, WidgetName::DocumentTab);
    setFixedHeight(Metrics::DOCUMENT_TAB_INACTIVE_HEIGHT);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    auto *layout = new QHBoxLayout(this);
    constexpr int CONTENT_INSET = Metrics::DOCUMENT_TAB_CONTENT_INSET;
    layout->setContentsMargins(CONTENT_INSET, Metrics::ZERO_INSET,
                               CONTENT_INSET, Metrics::ZERO_INSET);
    layout->setSpacing(Metrics::ZERO_SPACING);

    nameStack_ = new QStackedWidget(this);
    nameStack_->setFrameShape(QFrame::NoFrame);
    nameStack_->setAutoFillBackground(false);
    nameStack_->setAttribute(Qt::WA_TranslucentBackground);
    auto *nameButton = new DocumentTabNameButton(document_.name, nameStack_);
    nameButton_ = nameButton;
    setWidgetName(*nameButton_, WidgetName::DocumentTabNameButton);
    nameButton_->setProperty("uiTabNameButton", true);
    nameButton_->setProperty("uiTransparentControlFrame", true);
    nameButton_->setCheckable(true);
    nameButton_->setFlat(true);
    nameButton_->setAutoDefault(false);
    nameButton_->setFocusPolicy(Qt::NoFocus);
    nameButton_->setAutoFillBackground(false);
    nameButton_->setAttribute(Qt::WA_TranslucentBackground);
    nameButton->setDoubleClickHandler([this]() {
        beginRename();
    });
    nameButton->setDragHandlers([this](const QPoint& globalPosition, const bool dragStarted,
                                       const bool detached) {
        if (dragStarted) {
            emit activated(this);
        }
        emit dragMoved(this, globalPosition, detached);
    }, [this](const QPoint& globalPosition, const bool detached) {
        emit dragFinished(this, globalPosition, detached);
    });
    nameButton->setContextMenuHandler([this](const QPoint& globalPosition) {
        emit contextMenuRequested(this, globalPosition);
    });
    nameStack_->addWidget(nameButton_);

    renameEditor_ = new RenameTabLineEdit(nameStack_);
    nameStack_->addWidget(renameEditor_);
    nameStack_->setCurrentWidget(nameButton_);
    layout->addWidget(nameStack_);

    closeButton_ = new ToolButton(ButtonName::CloseWindow, this);
    setWidgetName(*closeButton_, WidgetName::DocumentTabCloseButton);
    closeButton_->setProperty("uiTabCloseButton", true);
    closeButton_->setAutoRaise(true);
    closeButton_->setFocusPolicy(Qt::NoFocus);
    closeButton_->setFixedSize(Metrics::DOCUMENT_TAB_CLOSE_BUTTON_SIZE,
                               Metrics::DOCUMENT_TAB_CLOSE_BUTTON_SIZE);
    closeButton_->setIconSize(QSize(Metrics::DOCUMENT_TAB_CLOSE_ICON_SIZE,
                                    Metrics::DOCUMENT_TAB_CLOSE_ICON_SIZE));
    closeButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(closeButton_);
    updateNameGeometry();

    connect(nameButton_, &QPushButton::clicked, this, [this]() {
        emit activated(this);
    });
    connect(renameEditor_, &RenameTabLineEdit::submitRequested, this,
            [this](const QString& name) {
                emit nameSubmitted(document_.id, name);
            });
    connect(renameEditor_, &RenameTabLineEdit::cancelRequested, this,
            [this]() {
                emit renameCanceled(document_.id);
            });
    connect(closeButton_, &QToolButton::clicked, this, [this]() {
        emit closeRequested(document_.id);
    });
    connect(closeButton_, &QWidget::customContextMenuRequested, this, [this](const QPoint& position) {
        emit contextMenuRequested(this, closeButton_->mapToGlobal(position));
    });
}

QString UI::DocumentTabWidget::title() const {
    return document_.name;
}

const UI::DocumentInfo& UI::DocumentTabWidget::document() const {
    return document_;
}

QPushButton *UI::DocumentTabWidget::nameButton() const {
    return nameButton_;
}

void UI::DocumentTabWidget::beginRename() {
    renameEditor_->setCancelOnFocusOut(document_.id == 0);
    const int editorWidth = qMax(Metrics::DOCUMENT_TAB_MINIMUM_RENAME_WIDTH, nameButton_->width());
    nameStack_->setFixedSize(editorWidth, tabHeight());
    renameEditor_->setFixedSize(editorWidth, tabHeight());
    setFixedWidth(editorWidth + closeButton_->width() + Metrics::DOCUMENT_TAB_TOTAL_CONTENT_INSET);
    renameEditor_->setText(document_.id == 0 ? QStringLiteral("Name") : document_.name);
    nameStack_->setCurrentWidget(renameEditor_);
    renameEditor_->setFocus(Qt::MouseFocusReason);
    renameEditor_->selectAll();
}

void UI::DocumentTabWidget::cancelRename() {
    nameStack_->setCurrentWidget(nameButton_);
    updateNameGeometry();
}

void UI::DocumentTabWidget::setDocumentName(const QString& name) {
    document_.name = name;
    nameStack_->setCurrentWidget(nameButton_);
    updateNameGeometry();
}

void UI::DocumentTabWidget::setDocumentInfo(const DocumentInfo& document) {
    document_ = document;
    setDocumentName(document.name);
}

void UI::DocumentTabWidget::setActive(const bool active) {
    if (active_ == active) {
        return;
    }
    active_ = active;
    nameButton_->setChecked(active);
    setFixedHeight(tabHeight());
    updateNameGeometry();
    update();
}

bool UI::DocumentTabWidget::isActive() const {
    return active_;
}

void UI::DocumentTabWidget::contextMenuEvent(QContextMenuEvent *event) {
    emit contextMenuRequested(this, event->globalPos());
    event->accept();
}

void UI::DocumentTabWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    if (active_) {
        painter.fillRect(rect(), AppTheme::currentPalette().tabActiveBackground);
        return;
    }

    const QRectF tabRect(rect());
    const qreal radius = qMin(static_cast<qreal>(Metrics::DOCUMENT_TAB_TOP_RADIUS),
                              qMin(tabRect.width() / 2.0, tabRect.height()));
    QPainterPath path;
    path.moveTo(tabRect.left(), tabRect.bottom());
    path.lineTo(tabRect.left(), tabRect.top() + radius);
    path.quadTo(tabRect.topLeft(), QPointF(tabRect.left() + radius, tabRect.top()));
    path.lineTo(tabRect.right() - radius, tabRect.top());
    path.quadTo(tabRect.topRight(), QPointF(tabRect.right(), tabRect.top() + radius));
    path.lineTo(tabRect.right(), tabRect.bottom());
    path.closeSubpath();

    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillPath(path, AppTheme::currentPalette().tabInactiveBackground);
}

int UI::DocumentTabWidget::tabHeight() const {
    return active_ ? Metrics::DOCUMENT_TABS_HEIGHT : Metrics::DOCUMENT_TAB_INACTIVE_HEIGHT;
}

void UI::DocumentTabWidget::updateNameGeometry() {
    const auto metrics = nameButton_->fontMetrics();
    const QString text = metrics.elidedText(document_.name, Qt::ElideMiddle,
                                            Metrics::DOCUMENT_TAB_MAXIMUM_NAME_WIDTH);
    nameButton_->setText(text);
    nameButton_->setAccessibleName(document_.name);
    nameButton_->setToolTip(document_.path.isEmpty() ? document_.name : document_.path);
    const int nameWidth = metrics.horizontalAdvance(text) + Metrics::DOCUMENT_TAB_TOTAL_NAME_PADDING;
    nameButton_->setFixedSize(nameWidth, tabHeight());
    nameStack_->setFixedSize(nameWidth, tabHeight());
    renameEditor_->setFixedSize(nameWidth, tabHeight());
    setFixedWidth(nameWidth + closeButton_->width() + Metrics::DOCUMENT_TAB_TOTAL_CONTENT_INSET);
}
