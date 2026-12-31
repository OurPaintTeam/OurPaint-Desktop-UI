#include "DocumentTabWidget.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QEnterEvent>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStackedWidget>
#include <QToolButton>
#include <functional>
#include <utility>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/TabMetrics.h"
#include "../../Controls/PlainToolTip.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"
#include "../../Resources/ResourceInitializer.h"
#include "RenameTabLineEdit.h"

namespace {
class ActiveTabMarker final : public QWidget {
public:
    enum class RoundedSide { Left, Right };

    ActiveTabMarker(const RoundedSide roundedSide, QWidget *parent) : QWidget(parent), roundedSide_(roundedSide) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
    }

    void setUsesActiveTabColor(const bool usesActiveTabColor) {
        if (usesActiveTabColor_ == usesActiveTabColor) {
            return;
        }
        usesActiveTabColor_ = usesActiveTabColor;
        update();
    }

protected:
    void paintEvent(QPaintEvent *event) override {
        QWidget::paintEvent(event);
        const QRectF markerRect(rect());
        const qreal radius =
            qMin(static_cast<qreal>(UI::Metrics::Tabs::DOCUMENT_TAB_ACTIVE_MARKER_RADIUS), qMin(markerRect.width(), markerRect.height() / 2.0));
        QPainterPath path;
        if (roundedSide_ == RoundedSide::Right) {
            path.moveTo(markerRect.left(), markerRect.top());
            path.lineTo(markerRect.right() - radius, markerRect.top());
            path.quadTo(markerRect.right(), markerRect.top(), markerRect.right(), markerRect.top() + radius);
            path.lineTo(markerRect.right(), markerRect.bottom() - radius);
            path.quadTo(markerRect.right(), markerRect.bottom(), markerRect.right() - radius, markerRect.bottom());
            path.lineTo(markerRect.left(), markerRect.bottom());
        } else {
            path.moveTo(markerRect.right(), markerRect.top());
            path.lineTo(markerRect.left() + radius, markerRect.top());
            path.quadTo(markerRect.left(), markerRect.top(), markerRect.left(), markerRect.top() + radius);
            path.lineTo(markerRect.left(), markerRect.bottom() - radius);
            path.quadTo(markerRect.left(), markerRect.bottom(), markerRect.left() + radius, markerRect.bottom());
            path.lineTo(markerRect.right(), markerRect.bottom());
        }
        path.closeSubpath();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        const auto &palette = UI::AppTheme::currentPalette();
        const QColor markerColor = usesActiveTabColor_ ? palette.tabActiveBackground : palette.documentTabsBackground;
        painter.setBrush(markerColor);
        painter.drawPath(path);
        const qreal outerEdgeX = roundedSide_ == RoundedSide::Right ? markerRect.left() : markerRect.right() - UI::Metrics::Geometry::FOUR_PIXELS;
        painter.fillRect(QRectF(outerEdgeX, markerRect.top(), UI::Metrics::Geometry::FOUR_PIXELS, markerRect.height()), markerColor);
    }

private:
    RoundedSide roundedSide_;
    bool usesActiveTabColor_{false};
};

class DocumentTabNameButton final : public QPushButton {
public:
    using QPushButton::QPushButton;

    void setDoubleClickHandler(std::function<void()> handler) { doubleClickHandler_ = std::move(handler); }

    void cancelDrag() {
        cancelled_ = true;
        dragging_ = false;
        detached_ = false;
        setDown(false);
    }

    void setDragHandlers(std::function<void(const QPoint &, bool)> moveHandler, std::function<void(const QPoint &, bool)> finishHandler) {
        dragMoveHandler_ = std::move(moveHandler);
        dragFinishHandler_ = std::move(finishHandler);
    }

    void setContextMenuHandler(std::function<void(const QPoint &)> handler) { contextMenuHandler_ = std::move(handler); }

protected:
    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            cancelled_ = false;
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
    bool updateDrag(const QPoint &position) {
        if (cancelled_) {
            return false;
        }
        const QPoint delta = position - pressGlobalPosition_;
#ifndef OURPAINT_WASM
        const bool detach = qAbs(delta.y()) >= UI::Metrics::Tabs::DOCUMENT_TAB_DETACH_VERTICAL_THRESHOLD;
#else
        constexpr bool detach = false;
#endif
        if (!dragging_ && !detach && qAbs(delta.x()) < QApplication::startDragDistance()) {
            return false;
        }
        dragging_ = true;
        detached_ = detached_ || detach;
        if (dragMoveHandler_) {
            dragMoveHandler_(position, detached_);
        }
        return true;
    }

    std::function<void()> doubleClickHandler_;
    std::function<void(const QPoint &)> contextMenuHandler_;
    std::function<void(const QPoint &, bool)> dragMoveHandler_;
    std::function<void(const QPoint &, bool)> dragFinishHandler_;
    QPoint pressGlobalPosition_;
    bool cancelled_{false};
    bool dragging_{false};
    bool detached_{false};
};
}  // namespace

UI::DocumentTabWidget::DocumentTabWidget(const DocumentInfo &document, QWidget *parent) : QWidget(parent), document_(document) {
    initializeResources();
    setWidgetName(*this, WidgetName::DocumentTab);
    setFixedHeight(Metrics::Tabs::DOCUMENT_TAB_INACTIVE_HEIGHT);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);

    auto *layout = new QHBoxLayout(this);
    constexpr int CONTENT_INSET = Metrics::Tabs::DOCUMENT_TAB_CONTENT_INSET;
    layout->setContentsMargins(CONTENT_INSET, Metrics::Geometry::ZERO_INSET, CONTENT_INSET, Metrics::Geometry::ZERO_INSET);
    layout->setSpacing(Metrics::Geometry::ZERO_SPACING);

    activeTabLeftMarker_ = new ActiveTabMarker(ActiveTabMarker::RoundedSide::Right, this);
    activeTabLeftMarker_->hide();
    layout->addWidget(activeTabLeftMarker_);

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
    nameButton_->setFocusPolicy(Qt::TabFocus);
    nameButton_->setAutoFillBackground(false);
    nameButton_->setAttribute(Qt::WA_TranslucentBackground);
    nameButton->setDoubleClickHandler([this]() { beginRename(); });
    nameButton->setDragHandlers([this](const QPoint &globalPosition, const bool detached) { emit dragMoved(this, globalPosition, detached); },
                                [this](const QPoint &globalPosition, const bool detached) { emit dragFinished(this, globalPosition, detached); });
    nameButton->setContextMenuHandler([this](const QPoint &globalPosition) { emit contextMenuRequested(this, globalPosition); });
    nameStack_->addWidget(nameButton_);

    renameEditor_ = new RenameTabLineEdit(nameStack_);
    nameStack_->addWidget(renameEditor_);
    nameStack_->setCurrentWidget(nameButton_);
    layout->addWidget(nameStack_);

    closeButton_ = new ToolButton(ButtonName::CloseWindow, this);
    setWidgetName(*closeButton_, WidgetName::DocumentTabCloseButton);
    closeButton_->setProperty("uiTabCloseButton", true);
    closeButton_->setAutoRaise(true);
    closeButton_->setFocusPolicy(Qt::TabFocus);
    TranslationManager::instance().registerToolTip(*closeButton_, TextId::TabClose);
    connect(&TranslationManager::instance(), &TranslationManager::languageChanged, this, &DocumentTabWidget::updateCloseLabel);
    closeButton_->setFixedSize(Metrics::Tabs::DOCUMENT_TAB_CLOSE_BUTTON_SIZE, Metrics::Tabs::DOCUMENT_TAB_CLOSE_BUTTON_SIZE);
    closeButton_->setIconSize(QSize(Metrics::Tabs::DOCUMENT_TAB_CLOSE_ICON_SIZE, Metrics::Tabs::DOCUMENT_TAB_CLOSE_ICON_SIZE));
    closeButton_->setContextMenuPolicy(Qt::CustomContextMenu);
    layout->addWidget(closeButton_);
    activeTabRightMarker_ = new ActiveTabMarker(ActiveTabMarker::RoundedSide::Left, this);
    activeTabRightMarker_->hide();
    layout->addWidget(activeTabRightMarker_);
    updateNameGeometry();

    connect(nameButton_, &QPushButton::clicked, this, [this]() { emit activated(this); });
    connect(renameEditor_, &RenameTabLineEdit::submitRequested, this, [this](const QString &name) { emit nameSubmitted(document_.id, name); });
    connect(renameEditor_, &RenameTabLineEdit::cancelRequested, this, [this]() { emit renameCanceled(document_.id); });
    connect(closeButton_, &QToolButton::clicked, this, [this]() { emit closeRequested(document_.id); });
    connect(closeButton_, &QWidget::customContextMenuRequested, this,
            [this](const QPoint &position) { emit contextMenuRequested(this, closeButton_->mapToGlobal(position)); });
}

QString UI::DocumentTabWidget::title() const { return document_.name; }

const UI::DocumentInfo &UI::DocumentTabWidget::document() const { return document_; }

void UI::DocumentTabWidget::cancelDrag() { static_cast<DocumentTabNameButton *>(nameButton_)->cancelDrag(); }

QPushButton *UI::DocumentTabWidget::nameButton() const { return nameButton_; }

void UI::DocumentTabWidget::beginRename() {
    emit appearanceChanged();
    renameEditor_->setCancelOnFocusOut(document_.id == 0);
    const int editorWidth = qMax(Metrics::Tabs::DOCUMENT_TAB_MINIMUM_RENAME_WIDTH, nameButton_->width());
    nameStack_->setFixedSize(editorWidth, tabHeight());
    renameEditor_->setFixedSize(editorWidth, tabHeight());
    const int activeMarkerCount = active_ ? (hasLeftTab_ ? Metrics::Geometry::TWO_PIXELS : 1) : Metrics::Geometry::ZERO_SIZE;
    const int activeMarkersWidth = Metrics::Tabs::DOCUMENT_TAB_ACTIVE_MARKER_WIDTH * activeMarkerCount;
    const int contentInset = active_ ? Metrics::Geometry::ZERO_SIZE : Metrics::Tabs::DOCUMENT_TAB_TOTAL_CONTENT_INSET;
    setFixedWidth(editorWidth + closeButton_->width() + contentInset + activeMarkersWidth);
    renameEditor_->setText(document_.id == 0 ? QStringLiteral("Name") : document_.name);
    nameStack_->setCurrentWidget(renameEditor_);
    renameEditor_->setFocus(Qt::MouseFocusReason);
    renameEditor_->selectAll();
}

void UI::DocumentTabWidget::cancelRename() {
    nameStack_->setCurrentWidget(nameButton_);
    updateNameGeometry();
}

void UI::DocumentTabWidget::setDocumentName(const QString &name) {
    document_.name = name;
    nameStack_->setCurrentWidget(nameButton_);
    updateNameGeometry();
}

void UI::DocumentTabWidget::setDocumentInfo(const DocumentInfo &document) {
    document_ = document;
    setDocumentName(document.name);
}

void UI::DocumentTabWidget::setActive(const bool active) {
    if (active_ == active) {
        return;
    }
    active_ = active;
    const int contentInset = active ? Metrics::Geometry::ZERO_INSET : Metrics::Tabs::DOCUMENT_TAB_CONTENT_INSET;
    layout()->setContentsMargins(contentInset, Metrics::Geometry::ZERO_INSET, contentInset, Metrics::Geometry::ZERO_INSET);
    nameButton_->setChecked(active);
    activeTabLeftMarker_->setVisible(active && hasLeftTab_);
    activeTabRightMarker_->setVisible(active);
    setFixedHeight(tabHeight());
    updateNameGeometry();
    update();
}

void UI::DocumentTabWidget::setHasLeftTab(const bool hasLeftTab) {
    if (hasLeftTab_ == hasLeftTab) {
        return;
    }
    hasLeftTab_ = hasLeftTab;
    activeTabLeftMarker_->setVisible(active_ && hasLeftTab_);
    updateNameGeometry();
    update();
}

void UI::DocumentTabWidget::setDetachedPreviewAppearance(const bool detached) {
    if (detachedPreview_ == detached) {
        return;
    }
    detachedPreview_ = detached;
    static_cast<ActiveTabMarker *>(activeTabLeftMarker_)->setUsesActiveTabColor(detached);
    static_cast<ActiveTabMarker *>(activeTabRightMarker_)->setUsesActiveTabColor(detached);
    update();
}

bool UI::DocumentTabWidget::isActive() const { return active_; }

void UI::DocumentTabWidget::contextMenuEvent(QContextMenuEvent *event) {
    emit contextMenuRequested(this, event->globalPos());
    event->accept();
}

void UI::DocumentTabWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    if (active_) {
        const auto &palette = AppTheme::currentPalette();
        painter.fillRect(rect(), palette.tabActiveBackground);
        const QColor markerColor = detachedPreview_ ? palette.tabActiveBackground : palette.documentTabsBackground;
        const int boundaryWidth = Metrics::Geometry::FOUR_PIXELS;
        if (hasLeftTab_) {
            painter.fillRect(QRect(rect().left(), rect().top(), boundaryWidth, rect().height()), markerColor);
        }
        painter.fillRect(QRect(rect().right() - boundaryWidth + Metrics::Geometry::ONE_PIXEL, rect().top(), boundaryWidth, rect().height()), markerColor);
        return;
    }

    const QRectF tabRect(rect());
    const qreal radius = qMin(static_cast<qreal>(Metrics::Tabs::DOCUMENT_TAB_TOP_RADIUS), qMin(tabRect.width() / 2.0, tabRect.height()));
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

int UI::DocumentTabWidget::tabHeight() const { return active_ ? Metrics::Tabs::DOCUMENT_TABS_HEIGHT : Metrics::Tabs::DOCUMENT_TAB_INACTIVE_HEIGHT; }

void UI::DocumentTabWidget::updateCloseLabel() {
    closeButton_->setAccessibleName(TranslationManager::translatedText(TextId::TabClose) + QLatin1Char(' ') + document_.name);
}

void UI::DocumentTabWidget::updateNameGeometry() {
    emit appearanceChanged();
    const auto metrics = nameButton_->fontMetrics();
    const QString text = metrics.elidedText(document_.name, Qt::ElideMiddle, Metrics::Tabs::DOCUMENT_TAB_MAXIMUM_NAME_WIDTH);
    nameButton_->setText(text);
    updateCloseLabel();
    nameButton_->setAccessibleName(document_.name);
    nameButton_->setToolTip(UI::Detail::plainToolTip(document_.path.isEmpty() ? document_.name : document_.path));
    const int nameWidth = metrics.horizontalAdvance(text) + Metrics::Tabs::DOCUMENT_TAB_TOTAL_NAME_PADDING;
    const int markerWidth = Metrics::Tabs::DOCUMENT_TAB_ACTIVE_MARKER_WIDTH;
    activeTabLeftMarker_->setFixedSize(markerWidth, tabHeight());
    activeTabRightMarker_->setFixedSize(markerWidth, tabHeight());
    nameButton_->setFixedSize(nameWidth, tabHeight());
    nameStack_->setFixedSize(nameWidth, tabHeight());
    renameEditor_->setFixedSize(nameWidth, tabHeight());
    const int activeMarkerCount = active_ ? (hasLeftTab_ ? Metrics::Geometry::TWO_PIXELS : 1) : Metrics::Geometry::ZERO_SIZE;
    const int activeMarkersWidth = markerWidth * activeMarkerCount;
    const int contentInset = active_ ? Metrics::Geometry::ZERO_SIZE : Metrics::Tabs::DOCUMENT_TAB_TOTAL_CONTENT_INSET;
    setFixedWidth(nameWidth + closeButton_->width() + contentInset + activeMarkersWidth);
}
