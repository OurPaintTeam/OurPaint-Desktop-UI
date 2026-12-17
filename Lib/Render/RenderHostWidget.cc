#include "RenderHostWidget.h"

#include "../Appearance/Metrics.h"
#include "../Controls/WidgetName.h"

#include <QCoreApplication>
#include <QEvent>
#include <QVBoxLayout>
#include <QWindow>

UI::RenderHostWidget::RenderHostWidget(QWidget *parent)
    : ThemePanelWidget(ThemeColorRole::RenderBackground, parent) {
    setWidgetName(*this, WidgetName::RenderHost);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    contentLayout()->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                                       Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    contentLayout()->setSpacing(Metrics::ZERO_SPACING);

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

bool UI::RenderHostWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == renderWidget_.data() && event) {
        switch (event->type()) {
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
