#include "PainterWidget.h"

#include <QMainWindow>
#include <QOpenGLWindow>
#include <QVBoxLayout>
#include <QtOpenGLWidgets/QOpenGLWidget>


UI::PainterWidget::PainterWidget(QWidget *parent) : QWidget(parent), layout_(new QVBoxLayout(this)) {
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setObjectName(QStringLiteral("PainterWidget"));
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);
    setLayout(layout_);
}


void UI::PainterWidget::setQOpenGLRender(QOpenGLWidget* newWidget) const {
    if (!newWidget) return;

    while (const auto item = layout_->takeAt(0)) {
        if (const auto w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    layout_->addWidget(newWidget);
}

void UI::PainterWidget::setQWindowRender(QWindow *renderWindow) {
    if (!renderWindow) { return; }

    while (const auto item = layout_->takeAt(0)) {
        if (const auto w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    const auto renderWidget = QWidget::createWindowContainer(renderWindow, this);
    if (!renderWidget) { return; }

    renderWidget->setFocusPolicy(Qt::StrongFocus);
    renderWidget->setObjectName(QStringLiteral("RenderWidget"));
    layout_->addWidget(renderWidget);
}
