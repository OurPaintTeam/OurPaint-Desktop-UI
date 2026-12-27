#include "ToolOverflowPanel.h"

#include <QEvent>
#include <QFrame>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QScrollArea>
#include <QScrollBar>
#include <QVBoxLayout>

#include "../Appearance/AppTheme.h"
#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/MenuMetrics.h"
#include "../Appearance/Metrics/ToolMetrics.h"

namespace {
Qt::WindowFlags toolOverflowPanelFlags() {
    const Qt::WindowFlags flags = Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus;
#ifdef Q_OS_LINUX
    return flags | Qt::ToolTip;
#else
    return flags | Qt::Tool;
#endif
}
}  // namespace

UI::ToolOverflowPanel::ToolOverflowPanel(const int buttonSize, QWidget *parent)
    : QWidget(parent, toolOverflowPanelFlags()), buttonSize_(qMax(Metrics::Geometry::ONE_PIXEL, buttonSize)) {
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_StyledBackground, false);
    setBackgroundRole(QPalette::Window);
    setFocusPolicy(Qt::NoFocus);
    setAutoFillBackground(false);

    auto *panelLayout = new QVBoxLayout(this);
    panelLayout->setContentsMargins(Metrics::Tools::TOOLS_OVERFLOW_PANEL_INSET, Metrics::Tools::TOOLS_OVERFLOW_PANEL_INSET,
                                    Metrics::Tools::TOOLS_OVERFLOW_PANEL_INSET, Metrics::Tools::TOOLS_OVERFLOW_PANEL_INSET);
    panelLayout->setSpacing(Metrics::Geometry::ZERO_SPACING);

    scrollArea_ = new QScrollArea(this);
    scrollArea_->setFrameShape(QFrame::NoFrame);
    scrollArea_->setWidgetResizable(false);
    scrollArea_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scrollArea_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea_->setBackgroundRole(QPalette::Window);
    scrollArea_->setAutoFillBackground(true);
    scrollArea_->viewport()->setBackgroundRole(QPalette::Window);
    scrollArea_->viewport()->setAutoFillBackground(true);
    scrollArea_->setFixedHeight(buttonSize_ + Metrics::Tools::TOOL_SCROLLBAR_HEIGHT);
    scrollArea_->horizontalScrollBar()->setFixedHeight(Metrics::Tools::TOOL_SCROLLBAR_HEIGHT);
    panelLayout->addWidget(scrollArea_);

    contentWidget_ = new QWidget(scrollArea_);
    contentWidget_->setBackgroundRole(QPalette::Window);
    contentWidget_->setAutoFillBackground(true);
    contentWidget_->setFixedHeight(buttonSize_);
    contentLayout_ = new QHBoxLayout(contentWidget_);
    contentLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                       Metrics::Geometry::ZERO_INSET);
    contentLayout_->setSpacing(Metrics::Tools::TOOLS_OVERFLOW_CONTENT_SPACING);
    scrollArea_->setWidget(contentWidget_);

    updateSurfaceBackground();
    setContentWidth(Metrics::Geometry::ONE_PIXEL);
    setViewportWidth(Metrics::Geometry::ONE_PIXEL);
}

QHBoxLayout *UI::ToolOverflowPanel::contentLayout() const { return contentLayout_; }

QWidget *UI::ToolOverflowPanel::contentWidget() const { return contentWidget_; }

void UI::ToolOverflowPanel::setContentWidth(const int width) { contentWidget_->setFixedSize(qMax(Metrics::Geometry::ONE_PIXEL, width), buttonSize_); }

void UI::ToolOverflowPanel::setViewportWidth(const int width) {
    const int safeWidth = qMax(Metrics::Geometry::ONE_PIXEL, width);
    scrollArea_->setFixedWidth(safeWidth);
    setFixedSize(safeWidth + Metrics::Tools::TOOLS_OVERFLOW_PANEL_TOTAL_INSET,
                 buttonSize_ + Metrics::Tools::TOOL_SCROLLBAR_HEIGHT + Metrics::Tools::TOOLS_OVERFLOW_PANEL_TOTAL_INSET);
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
    const QRectF panelRect =
        QRectF(rect()).adjusted(Metrics::Geometry::HALF_PIXEL, Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL, -Metrics::Geometry::HALF_PIXEL);
    QPainterPath panelPath;
    panelPath.addRoundedRect(panelRect, Metrics::Menus::MENU_RADIUS, Metrics::Menus::MENU_RADIUS);

    painter.fillPath(panelPath, AppTheme::currentPalette().panelBackground);
    painter.setPen(QPen(AppTheme::currentPalette().panelBorder, Metrics::Geometry::ONE_PIXEL));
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
