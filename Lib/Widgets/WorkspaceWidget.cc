#include "WorkspaceWidget.h"

#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Appearance/Metrics/WorkspaceMetrics.h"
#include "../Controls/WidgetName.h"
#include "../Render/RenderHostWidget.h"

UI::WorkspaceWidget::WorkspaceWidget(QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, WidgetName::Workspace);
    setBackgroundRole(QPalette::AlternateBase);
    setAutoFillBackground(false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    contentLayout_ = new QVBoxLayout(this);
    contentLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                       Metrics::Geometry::ZERO_INSET);
    contentLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);

    controlsLayout_ = new QVBoxLayout;
    controlsLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                        Metrics::Geometry::ZERO_INSET);
    controlsLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
    contentLayout_->addLayout(controlsLayout_);

    headerLayout_ = new QVBoxLayout;
    headerLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                      Metrics::Geometry::ZERO_INSET);
    headerLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
    contentLayout_->addLayout(headerLayout_);

    auto *renderLayout = new QVBoxLayout;
    renderLayout->setContentsMargins(Metrics::Workspace::RENDER_HOST_OUTER_INSET, Metrics::Workspace::RENDER_HOST_OUTER_INSET,
                                     Metrics::Workspace::RENDER_HOST_OUTER_INSET, Metrics::Workspace::RENDER_HOST_OUTER_INSET);
    renderHostWidget_ = new RenderHostWidget(this);
    renderLayout->addWidget(renderHostWidget_);
    contentLayout_->addLayout(renderLayout, 1);
}

QVBoxLayout *UI::WorkspaceWidget::contentLayout() const { return contentLayout_; }

QVBoxLayout *UI::WorkspaceWidget::controlsLayout() const { return controlsLayout_; }

QVBoxLayout *UI::WorkspaceWidget::headerLayout() const { return headerLayout_; }

void UI::WorkspaceWidget::clearRender() { renderHostWidget_->clearRender(); }

void UI::WorkspaceWidget::setQWindowRender(QWindow *renderWindow) { renderHostWidget_->setQWindowRender(renderWindow); }

void UI::WorkspaceWidget::setRenderVisible(const bool visible) { renderHostWidget_->setRenderVisible(visible); }

void UI::WorkspaceWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(backgroundRole()));
    painter.drawRoundedRect(
        rect().adjusted(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, -Metrics::Geometry::ONE_PIXEL, -Metrics::Geometry::ONE_PIXEL),
        Metrics::Workspace::WORKSPACE_RADIUS, Metrics::Workspace::WORKSPACE_RADIUS);
}
