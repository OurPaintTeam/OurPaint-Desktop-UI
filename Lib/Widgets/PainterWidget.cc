#include "PainterWidget.h"

#include <QMainWindow>
#include <QOpenGLWindow>
#include <QVBoxLayout>


UI::PainterWidget::PainterWidget(QWidget* parent) : QWidget(parent), layout_(new QVBoxLayout(this)) {
    setAttribute(Qt::WA_StyledBackground, true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setObjectName(QStringLiteral("PainterWidget"));
    layout_->setContentsMargins(0, 0, 0, 0);
    layout_->setSpacing(0);
    setLayout(layout_);
}


void UI::PainterWidget::setQOpenGL(QOpenGLWindow* renderWindow) {
    if (!renderWindow) { return; }
    if (renderWidget_) {
        layout_->removeWidget(renderWidget_);
        renderWidget_->deleteLater();
        renderWidget_ = nullptr;
    }
    // OpenGL setup
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(3, 3);
    format.setProfile(QSurfaceFormat::CoreProfile);
    constexpr auto depth = 24;
    constexpr auto stencil = 8;
    format.setDepthBufferSize(depth);
    format.setStencilBufferSize(stencil);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);

    renderWindow->setFormat(format);

    renderWidget_ = QWidget::createWindowContainer(renderWindow, this);
    renderWidget_->setFocusPolicy(Qt::StrongFocus);
    layout_->addWidget(renderWidget_);
}


void UI::PainterWidget::setQWindowRender(QWindow* renderWindow) {
    if (!renderWindow) { return; }
    if (renderWidget_) {
        layout_->removeWidget(renderWidget_);
        renderWidget_->deleteLater();
        renderWidget_ = nullptr;
    }
    renderWidget_ = QWidget::createWindowContainer(renderWindow, this);
    renderWidget_->setFocusPolicy(Qt::StrongFocus);
    layout_->addWidget(renderWidget_);
    renderWidget_->setObjectName("RenderWidget");
}
QWidget* UI::PainterWidget::getRenderWidget() const { return renderWidget_; }
