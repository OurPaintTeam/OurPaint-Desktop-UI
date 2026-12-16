#include "WorkspaceWidget.h"

#include "../Render/PainterWidget.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"

#include <QPaintEvent>
#include <QPainter>
#include <QVBoxLayout>

UI::WorkspaceWidget::WorkspaceWidget(QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, WidgetName::Workspace);
    setBackgroundRole(QPalette::AlternateBase);
    setAutoFillBackground(false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    contentLayout_ = new QVBoxLayout(this);
    contentLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    contentLayout_->setSpacing(Metrics::ZERO_SPACING);

    controlsLayout_ = new QVBoxLayout;
    controlsLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                        Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    controlsLayout_->setSpacing(Metrics::ZERO_SPACING);
    contentLayout_->addLayout(controlsLayout_);

    headerLayout_ = new QVBoxLayout;
    headerLayout_->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                     Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    headerLayout_->setSpacing(Metrics::ZERO_SPACING);
    contentLayout_->addLayout(headerLayout_);

    auto *painterLayout = new QVBoxLayout;
    painterLayout->setContentsMargins(Metrics::PAINTER_OUTER_INSET, Metrics::PAINTER_OUTER_INSET,
                                      Metrics::PAINTER_OUTER_INSET, Metrics::PAINTER_OUTER_INSET);
    painterWidget_ = new PainterWidget(this);
    painterLayout->addWidget(painterWidget_);
    contentLayout_->addLayout(painterLayout, 1);
}

QVBoxLayout *UI::WorkspaceWidget::contentLayout() const {
    return contentLayout_;
}

QVBoxLayout *UI::WorkspaceWidget::controlsLayout() const {
    return controlsLayout_;
}

QVBoxLayout *UI::WorkspaceWidget::headerLayout() const {
    return headerLayout_;
}

#ifndef OURPAINT_WASM
void UI::WorkspaceWidget::setQOpenGLRender(QOpenGLWidget *renderWidget) {
    painterWidget_->setQOpenGLRender(renderWidget);
}
#endif

void UI::WorkspaceWidget::clearRender() {
    painterWidget_->clearRender();
}

void UI::WorkspaceWidget::setQWindowRender(QWindow *renderWindow) {
    painterWidget_->setQWindowRender(renderWindow);
}

void UI::WorkspaceWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(backgroundRole()));
    painter.drawRoundedRect(rect().adjusted(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                                -Metrics::ONE_PIXEL, -Metrics::ONE_PIXEL),
                            Metrics::WORKSPACE_RADIUS, Metrics::WORKSPACE_RADIUS);
}
