#include "RenderHostWidget.h"

#include <QCoreApplication>
#include <QEvent>
#include <QVBoxLayout>
#include <QWindow>

#include "../Appearance/Metrics/GeometryMetrics.h"
#include "../Controls/WidgetName.h"

UI::RenderHostWidget::RenderHostWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::RenderBackground, parent) {
    setWidgetName(*this, WidgetName::RenderHost);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    contentLayout()->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                        Metrics::Geometry::ZERO_INSET);
    contentLayout()->setSpacing(Metrics::Geometry::ZERO_SPACING);
}

void UI::RenderHostWidget::setQWindowRender(QWindow *renderWindow) {
    if (!renderWindow || renderWindow_ == renderWindow) {
        return;
    }

    clearRender();
    auto *container = QWidget::createWindowContainer(renderWindow, this);
    assignObjectName(*container, QStringLiteral("ui.workspace.renderContainer"));
    container->setFocusPolicy(Qt::StrongFocus);
    container->setAcceptDrops(true);
    container->installEventFilter(this);
    renderWidget_ = container;
    renderWindow_ = renderWindow;
    contentLayout()->addWidget(container);
}

void UI::RenderHostWidget::clearRender() {
    if (!renderWidget_) {
        return;
    }

    QWidget *oldRenderWidget = renderWidget_.data();
    contentLayout()->removeWidget(oldRenderWidget);
    renderWidget_.clear();
    renderWindow_.clear();
    delete oldRenderWidget;
}

void UI::RenderHostWidget::setRenderVisible(const bool visible) {
    if (renderWidget_) {
        renderWidget_->setVisible(visible);
    }
}

bool UI::RenderHostWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == renderWidget_.data() && event) {
        switch (event->type()) {
            case QEvent::Resize:
                if (renderWindow_ && renderWindow_->isExposed()) {
                    renderWindow_->requestUpdate();
                }
                break;
            case QEvent::DragEnter:
            case QEvent::DragMove:
            case QEvent::DragLeave:
            case QEvent::Drop: {
                QWidget *topLevelWindow = window();
                if (topLevelWindow && topLevelWindow != this) {
                    QCoreApplication::sendEvent(topLevelWindow, event);
                    return true;
                }
                break;
            }
            default:
                break;
        }
    }
    return ThemePanelWidget::eventFilter(watched, event);
}
