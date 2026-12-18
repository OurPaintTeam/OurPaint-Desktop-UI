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

#ifdef OURPAINT_WASM
        void setDragMoveHandler(std::function<void(const QPoint&, bool)> handler) {
            dragMoveHandler_ = std::move(handler);
        }
#else
        void setDragHandlers(std::function<void(const QPoint&, bool, bool)> moveHandler,
                             std::function<void(const QPoint&, bool)> finishHandler) {
            dragMoveHandler_ = std::move(moveHandler);
            dragFinishHandler_ = std::move(finishHandler);
        }
#endif

        void setContextMenuHandler(std::function<void(const QPoint&)> handler) {
            contextMenuHandler_ = std::move(handler);
        }

    protected:
        void mousePressEvent(QMouseEvent *event) override {
            if (event->button() == Qt::LeftButton) {
                pressGlobalPosition_ = event->globalPosition().toPoint();
                dragging_ = false;
#ifndef OURPAINT_WASM
                detached_ = false;
#endif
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
#ifndef OURPAINT_WASM
                const bool detached = detached_;
#endif
                dragging_ = false;
#ifndef OURPAINT_WASM
                detached_ = false;
#endif
                setDown(false);
                event->accept();
#ifndef OURPAINT_WASM
                if (dragFinishHandler_) {
                    dragFinishHandler_(position, detached);
                }
#endif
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
#ifdef OURPAINT_WASM
            if (!dragging_ && qAbs(delta.x()) < QApplication::startDragDistance()) {
#else
            const bool detach = qAbs(delta.y()) >= UI::Metrics::DOCUMENT_TAB_DETACH_VERTICAL_THRESHOLD;
            if (!dragging_ && !detach && qAbs(delta.x()) < QApplication::startDragDistance()) {
#endif
                return false;
            }
            const bool started = !dragging_;
            dragging_ = true;
#ifdef OURPAINT_WASM
            if (dragMoveHandler_) {
                dragMoveHandler_(position, started);
            }
#else
            detached_ = detached_ || detach;
            if (dragMoveHandler_) {
                dragMoveHandler_(position, started, detached_);
            }
#endif
            return true;
        }

        std::function<void()> doubleClickHandler_;
        std::function<void(const QPoint&)> contextMenuHandler_;
#ifdef OURPAINT_WASM
        std::function<void(const QPoint&, bool)> dragMoveHandler_;
#else
        std::function<void(const QPoint&, bool, bool)> dragMoveHandler_;
        std::function<void(const QPoint&, bool)> dragFinishHandler_;
#endif
        QPoint pressGlobalPosition_;
        bool dragging_{false};
#ifndef OURPAINT_WASM
        bool detached_{false};
#endif
    };
}

UI::DocumentTabWidget::DocumentTabWidget(const DocumentInfo& document, QWidget *parent)
    : QWidget(parent), document_(document) {
    initializeResources();
    setWidgetName(*this, WidgetName::DocumentTab);
    setFixedHeight(Metrics::DOCUMENT_TABS_HEIGHT);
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
#ifdef OURPAINT_WASM
    nameButton->setDragMoveHandler([this](const QPoint& globalPosition, const bool dragStarted) {
        if (dragStarted) {
            emit activated(this);
        }
        emit dragMoved(this, globalPosition);
    });
#else
    nameButton->setDragHandlers([this](const QPoint& globalPosition, const bool dragStarted,
                                       const bool detached) {
        if (dragStarted) {
            emit activated(this);
        }
        emit dragMoved(this, globalPosition, detached);
    }, [this](const QPoint& globalPosition, const bool detached) {
        emit dragFinished(this, globalPosition, detached);
    });
#endif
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
    nameStack_->setFixedSize(editorWidth, Metrics::DOCUMENT_TABS_HEIGHT);
    renameEditor_->setFixedSize(editorWidth, Metrics::DOCUMENT_TABS_HEIGHT);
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
    painter.fillRect(rect(), active_ ? AppTheme::currentPalette().tabActiveBackground
                                     : AppTheme::currentPalette().tabInactiveBackground);
}

void UI::DocumentTabWidget::updateNameGeometry() {
    const auto metrics = nameButton_->fontMetrics();
    const QString text = metrics.elidedText(document_.name, Qt::ElideMiddle,
                                            Metrics::DOCUMENT_TAB_MAXIMUM_NAME_WIDTH);
    nameButton_->setText(text);
    nameButton_->setAccessibleName(document_.name);
    nameButton_->setToolTip(document_.path.isEmpty() ? document_.name : document_.path);
    const int nameWidth = metrics.horizontalAdvance(text) + Metrics::DOCUMENT_TAB_TOTAL_NAME_PADDING;
    nameButton_->setFixedSize(nameWidth, Metrics::DOCUMENT_TABS_HEIGHT);
    nameStack_->setFixedSize(nameWidth, Metrics::DOCUMENT_TABS_HEIGHT);
    renameEditor_->setFixedSize(nameWidth, Metrics::DOCUMENT_TABS_HEIGHT);
    setFixedWidth(nameWidth + closeButton_->width() + Metrics::DOCUMENT_TAB_TOTAL_CONTENT_INSET);
}
