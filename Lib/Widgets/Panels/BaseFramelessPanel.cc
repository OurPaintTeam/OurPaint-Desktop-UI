#include "BaseFramelessPanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWindow>

namespace {
}

UI::BaseFramelessPanel::BaseFramelessPanel(const TextId title, QWidget *parent)
    : QWidget(parent, Qt::Tool | Qt::FramelessWindowHint) {
    setWidgetName(*this, WidgetName::BaseFramelessPanel);
    setAttribute(Qt::WA_TranslucentBackground);
    setMouseTracking(true);
    setMinimumSize(Metrics::FRAMELESS_PANEL_MINIMUM_WIDTH, Metrics::FRAMELESS_PANEL_MINIMUM_HEIGHT);
    resize(Metrics::FRAMELESS_PANEL_DEFAULT_WIDTH, Metrics::FRAMELESS_PANEL_DEFAULT_HEIGHT);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET,
                                   Metrics::FRAMELESS_PANEL_LAYOUT_INSET);
    mainLayout->setSpacing(Metrics::ZERO_SPACING);

    titleBar_ = new QWidget(this);
    setWidgetName(*titleBar_, WidgetName::PanelTitleBar);
    titleBar_->setFixedHeight(Metrics::FRAMELESS_PANEL_TITLE_BAR_HEIGHT);
    titleBar_->installEventFilter(this);
    auto *titleLayout = new QHBoxLayout(titleBar_);
    titleLayout->setContentsMargins(Metrics::FRAMELESS_PANEL_TITLE_LEFT_INSET, Metrics::ZERO_INSET,
                                    Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    titleLayout->setSpacing(Metrics::FRAMELESS_PANEL_TITLE_SPACING);

    titleLabel_ = new QLabel(titleBar_);
    setWidgetName(*titleLabel_, WidgetName::PanelTitle);
    titleLabel_->setAttribute(Qt::WA_TransparentForMouseEvents);
    titleLabel_->setFont(AppTheme::font(TypographyRole::SectionTitle));
    TranslationManager::instance().registerLabel(*titleLabel_, title);
    titleLayout->addWidget(titleLabel_, 1);

    auto *closeButton = new ToolButton(ButtonName::CloseWindow, titleBar_);
    setWidgetName(*closeButton, WidgetName::PanelCloseButton);
    closeButton->setFixedSize(Metrics::FRAMELESS_PANEL_CLOSE_BUTTON_SIZE,
                              Metrics::FRAMELESS_PANEL_CLOSE_BUTTON_SIZE);
    closeButton->setIconSize(QSize(Metrics::ICON_SIZE, Metrics::ICON_SIZE));
    closeButton->setFocusPolicy(Qt::NoFocus);
    titleLayout->addWidget(closeButton);
    connect(closeButton, &QToolButton::clicked, this, &QWidget::close);

    mainLayout->addWidget(titleBar_);
    auto *centralWidget = new QWidget(this);
    setWidgetName(*centralWidget, WidgetName::PanelCentralWidget);
    centralLayout_ = new QVBoxLayout(centralWidget);
    centralLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    centralLayout_->setSpacing(Metrics::ZERO_SPACING);
    mainLayout->addWidget(centralWidget, 1);
}

QVBoxLayout *UI::BaseFramelessPanel::centralLayout() const {
    return centralLayout_;
}

void UI::BaseFramelessPanel::setResizeEnabled(const bool enabled) {
    resizeEnabled_ = enabled;
    resizing_ = false;
    unsetCursor();
}

bool UI::BaseFramelessPanel::isResizeEnabled() const {
    return resizeEnabled_;
}

void UI::BaseFramelessPanel::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(AppTheme::currentPalette().panelBorder);
    painter.setBrush(AppTheme::currentPalette().panelBackground);
    painter.drawRoundedRect(rect().adjusted(Metrics::ONE_PIXEL, Metrics::ONE_PIXEL,
                                            -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL),
                            Metrics::FRAMELESS_PANEL_RADIUS, Metrics::FRAMELESS_PANEL_RADIUS);
}

Qt::Edges UI::BaseFramelessPanel::resizeEdgesAt(const QPoint& position) const {
    if (!resizeEnabled_) {
        return {};
    }
    Qt::Edges edges;
    if (position.x() < Metrics::FRAMELESS_PANEL_RESIZE_BORDER) {
        edges |= Qt::LeftEdge;
    } else if (position.x() >= width() - Metrics::FRAMELESS_PANEL_RESIZE_BORDER) {
        edges |= Qt::RightEdge;
    }
    if (position.y() < Metrics::FRAMELESS_PANEL_RESIZE_BORDER) {
        edges |= Qt::TopEdge;
    } else if (position.y() >= height() - Metrics::FRAMELESS_PANEL_RESIZE_BORDER) {
        edges |= Qt::BottomEdge;
    }
    return edges;
}

void UI::BaseFramelessPanel::updateResizeCursor(const QPoint& position) {
    const auto edges = resizeEdgesAt(position);
    if ((edges & Qt::LeftEdge && edges & Qt::TopEdge) ||
        (edges & Qt::RightEdge && edges & Qt::BottomEdge)) {
        setCursor(Qt::SizeFDiagCursor);
    } else if ((edges & Qt::RightEdge && edges & Qt::TopEdge) ||
               (edges & Qt::LeftEdge && edges & Qt::BottomEdge)) {
        setCursor(Qt::SizeBDiagCursor);
    } else if (edges & (Qt::LeftEdge | Qt::RightEdge)) {
        setCursor(Qt::SizeHorCursor);
    } else if (edges & (Qt::TopEdge | Qt::BottomEdge)) {
        setCursor(Qt::SizeVerCursor);
    } else {
        unsetCursor();
    }
}

void UI::BaseFramelessPanel::resizeFromGlobalPosition(const QPoint& position) {
    const QPoint delta = position - initialGlobalPosition_;
    QRect geometry = initialGeometry_;
    if (activeResizeEdges_ & Qt::LeftEdge) {
        const int nextWidth = qBound(minimumWidth(), initialGeometry_.width() - delta.x(), maximumWidth());
        geometry.setX(initialGeometry_.x() + initialGeometry_.width() - nextWidth);
        geometry.setWidth(nextWidth);
    } else if (activeResizeEdges_ & Qt::RightEdge) {
        geometry.setWidth(qBound(minimumWidth(), initialGeometry_.width() + delta.x(), maximumWidth()));
    }
    if (activeResizeEdges_ & Qt::TopEdge) {
        const int nextHeight = qBound(minimumHeight(), initialGeometry_.height() - delta.y(), maximumHeight());
        geometry.setY(initialGeometry_.y() + initialGeometry_.height() - nextHeight);
        geometry.setHeight(nextHeight);
    } else if (activeResizeEdges_ & Qt::BottomEdge) {
        geometry.setHeight(qBound(minimumHeight(), initialGeometry_.height() + delta.y(), maximumHeight()));
    }
    setGeometry(geometry);
}

void UI::BaseFramelessPanel::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        activeResizeEdges_ = resizeEdgesAt(event->position().toPoint());
        if (activeResizeEdges_) {
            resizing_ = true;
            initialGlobalPosition_ = event->globalPosition().toPoint();
            initialGeometry_ = geometry();
            event->accept();
            return;
        }
    }
    QWidget::mousePressEvent(event);
}

void UI::BaseFramelessPanel::mouseMoveEvent(QMouseEvent *event) {
    if (resizing_) {
        resizeFromGlobalPosition(event->globalPosition().toPoint());
        event->accept();
        return;
    }
    updateResizeCursor(event->position().toPoint());
    QWidget::mouseMoveEvent(event);
}

void UI::BaseFramelessPanel::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && resizing_) {
        resizing_ = false;
        event->accept();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void UI::BaseFramelessPanel::leaveEvent(QEvent *event) {
    unsetCursor();
    QWidget::leaveEvent(event);
}

bool UI::BaseFramelessPanel::eventFilter(QObject *watched, QEvent *event) {
    if (watched != titleBar_) {
        return QWidget::eventFilter(watched, event);
    }
    if (event->type() == QEvent::MouseButtonPress) {
        auto *mouse = static_cast<QMouseEvent *>(event);
        if (mouse->button() == Qt::LeftButton) {
            auto *handle = windowHandle();
            if (handle && handle->startSystemMove()) {
                return true;
            }
            moving_ = true;
            moveOffset_ = mouse->globalPosition().toPoint() - frameGeometry().topLeft();
            return true;
        }
    } else if (event->type() == QEvent::MouseMove && moving_) {
        const auto *mouse = static_cast<QMouseEvent *>(event);
        move(mouse->globalPosition().toPoint() - moveOffset_);
        return true;
    } else if (event->type() == QEvent::MouseButtonRelease && moving_) {
        moving_ = false;
        return true;
    }
    return QWidget::eventFilter(watched, event);
}
