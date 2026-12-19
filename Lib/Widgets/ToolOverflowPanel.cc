#include "ToolOverflowPanel.h"

#include "../Appearance/AppTheme.h"
#include "../Appearance/Metrics.h"

#include <QFrame>
#include <QEvent>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QPalette>
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

namespace {
    Qt::WindowFlags toolOverflowPanelFlags() {
        const Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus;
#ifdef Q_OS_LINUX
        return flags | Qt::ToolTip;
#else
        return flags | Qt::Tool;
#endif
    }
}

UI::ToolOverflowPanel::ToolOverflowPanel(const int buttonSize, QWidget *parent)
    : QWidget(parent, toolOverflowPanelFlags()),
      buttonSize_(qMax(Metrics::ONE_PIXEL, buttonSize)) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_StyledBackground, false);
    setBackgroundRole(QPalette::Window);
    setFocusPolicy(Qt::NoFocus);
    setAutoFillBackground(false);

    auto *panelLayout = new QVBoxLayout(this);
    panelLayout->setContentsMargins(Metrics::TOOLS_OVERFLOW_PANEL_INSET, Metrics::TOOLS_OVERFLOW_PANEL_INSET,
                               Metrics::TOOLS_OVERFLOW_PANEL_INSET, Metrics::TOOLS_OVERFLOW_PANEL_INSET);
    panelLayout->setSpacing(Metrics::ZERO_SPACING);

    scrollArea_ = new QScrollArea(this);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    scrollArea_->setWidgetResizable(false);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setBackgroundRole(QPalette::Window);
    scrollArea_->setAutoFillBackground(true);
    scrollArea_->viewport()->setBackgroundRole(QPalette::Window);
    scrollArea_->viewport()->setAutoFillBackground(true);
    scrollArea_->setFixedHeight(buttonSize_ + Metrics::TOOL_SCROLLBAR_HEIGHT);
    scrollArea_->horizontalScrollBar()->setFixedHeight(Metrics::TOOL_SCROLLBAR_HEIGHT);
    panelLayout->addWidget(scrollArea_);

    contentWidget_ = new QWidget(scrollArea_);
    contentWidget_->setBackgroundRole(QPalette::Window);
    contentWidget_->setAutoFillBackground(true);
    contentWidget_->setFixedHeight(buttonSize_);
    contentLayout_ = new QHBoxLayout(contentWidget_);
    contentLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    contentLayout_->setSpacing(Metrics::TOOLS_OVERFLOW_CONTENT_SPACING);
    scrollArea_->setWidget(contentWidget_);

    updateSurfaceBackground();
    setContentWidth(Metrics::ONE_PIXEL);
    setViewportWidth(Metrics::ONE_PIXEL);
}

QHBoxLayout *UI::ToolOverflowPanel::contentLayout() const {
    return contentLayout_;
}

QWidget *UI::ToolOverflowPanel::contentWidget() const {
    return contentWidget_;
}

void UI::ToolOverflowPanel::setContentWidth(const int width) {
    contentWidget_->setFixedSize(qMax(Metrics::ONE_PIXEL, width), buttonSize_);
}

void UI::ToolOverflowPanel::setViewportWidth(const int width) {
    const int safeWidth = qMax(Metrics::ONE_PIXEL, width);
    scrollArea_->setFixedWidth(safeWidth);
    setFixedSize(safeWidth + Metrics::TOOLS_OVERFLOW_PANEL_TOTAL_INSET,
                 buttonSize_ + Metrics::TOOL_SCROLLBAR_HEIGHT +
                     Metrics::TOOLS_OVERFLOW_PANEL_TOTAL_INSET);
}

void UI::ToolOverflowPanel::updateSurfaceBackground() {
    const QColor background = AppTheme::currentPalette().panelBackground;
    const auto setBackground = [background](QWidget *widget) {
        if (!widget) {
            return;
        }
        QPalette widgetPalette = widget->palette();
        widgetPalette.setColor(QPalette::Window, background);
        widgetPalette.setColor(QPalette::Base, background);
        widget->setPalette(widgetPalette);
    };

    setBackground(scrollArea_);
    setBackground(scrollArea_ ? scrollArea_->viewport() : nullptr);
    setBackground(contentWidget_);
    update();
}

void UI::ToolOverflowPanel::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.setCompositionMode(QPainter::CompositionMode_Clear);
    painter.fillRect(rect(), Qt::transparent);
    painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter.setRenderHint(QPainter::Antialiasing);
    const QRectF panelRect = QRectF(rect()).adjusted(Metrics::HALF_PIXEL, Metrics::HALF_PIXEL,
                                                               -Metrics::HALF_PIXEL, -Metrics::HALF_PIXEL);
    QPainterPath panelPath;
    panelPath.addRoundedRect(panelRect, Metrics::MENU_RADIUS, Metrics::MENU_RADIUS);

    painter.fillPath(panelPath, AppTheme::currentPalette().panelBackground);
    painter.setPen(QPen(AppTheme::currentPalette().panelBorder, Metrics::ONE_PIXEL));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(panelPath);
}

void UI::ToolOverflowPanel::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        updateSurfaceBackground();
    }
}

void UI::ToolOverflowPanel::hideEvent(QHideEvent *event) {
    QWidget::hideEvent(event);
    emit hidden();
}
