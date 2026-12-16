#include "PainterWidget.h"

#include "UIPainter.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"

#include <QOpenGLWidget>
#include <QVBoxLayout>
#include <QWindow>

UI::PainterWidget::PainterWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::PainterBackground, parent) {
    setWidgetName(*this, WidgetName::Painter);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    contentLayout()->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    contentLayout()->setSpacing(Metrics::ZERO_SPACING);

    auto *uiPainter = new UIPainter(this);
    renderWidget_ = uiPainter;
    contentLayout()->addWidget(uiPainter);
}

void UI::PainterWidget::setQOpenGLRender(QOpenGLWidget *newWidget) {
    if (!newWidget || renderWidget_ == newWidget) {
        return;
    }

    clearRender();
    setWidgetName(*newWidget, WidgetName::RenderCanvas);
    newWidget->setParent(this);
    renderWidget_ = newWidget;
    contentLayout()->addWidget(newWidget);
}

void UI::PainterWidget::setQWindowRender(QWindow *renderWindow) {
    if (!renderWindow || renderWindow_ == renderWindow) {
        return;
    }

    clearRender();
    auto *container = QWidget::createWindowContainer(renderWindow, this);
    assignObjectName(*container, QStringLiteral("ui.workspace.renderContainer"));
    container->setFocusPolicy(Qt::StrongFocus);
    renderWidget_ = container;
    renderWindow_ = renderWindow;
    contentLayout()->addWidget(container);
}

void UI::PainterWidget::clearRender() {
    if (!renderWidget_) {
        return;
    }

    QWidget *oldRenderWidget = renderWidget_.data();
    contentLayout()->removeWidget(oldRenderWidget);
    renderWidget_.clear();
    renderWindow_.clear();
    delete oldRenderWidget;
}
