#include "PanelRenderer.h"

#include <rhi/qrhi.h>
#include <rhi/qshader.h>

#include <QFile>
#include <array>
#include <memory>

#include "../NavigationSurface.h"

namespace {
constexpr int FLOATS_PER_VERTEX = 4;
constexpr int VERTEX_COUNT = 4;
using Quad = std::array<float, FLOATS_PER_VERTEX * VERTEX_COUNT>;

struct Parameters {
    std::array<float, FLOATS_PER_VERTEX> shape;
    std::array<float, FLOATS_PER_VERTEX> color;
};

QShader loadShader(const QString &resource) {
    QFile file(resource);
    if (!file.open(QFile::ReadOnly)) {
        return {};
    }
    return QShader::fromSerialized(file.readAll());
}

}  // namespace

bool UI::Detail::PanelRenderer::initialize(QRhi *device, QRhiRenderTarget *target) {
    if (!device || !target) {
        return false;
    }
    if (device_ == device && pipeline_ && format_ == target->renderPassDescriptor()->serializedFormat()) {
        return true;
    }
    release();
    device_ = device;
    format_ = target->renderPassDescriptor()->serializedFormat();
    if (!createResources(target)) {
        release();
        return false;
    }
    return true;
}

bool UI::Detail::PanelRenderer::render(QRhi *device, QRhiCommandBuffer *commands, QRhiRenderTarget *target, const NavigationSurface &surface) {
    if (!pipeline_ || device_ != device || !target || !commands) {
        return false;
    }
    if (surface != surface_) {
        surface_ = surface;
        dirty_ = true;
    }
    const auto size = target->pixelSize();
    commands->beginPass(target, Qt::transparent, {1.0f, 0}, updates());
    commands->setGraphicsPipeline(pipeline_.get());
    commands->setViewport({0, 0, float(size.width()), float(size.height())});
    commands->setShaderResources(bindings_.get());
    const QRhiCommandBuffer::VertexInput input(vertices_.get(), 0);
    commands->setVertexInput(0, 1, &input);
    commands->draw(VERTEX_COUNT);
    commands->endPass();
    return true;
}

void UI::Detail::PanelRenderer::release() {
    pipeline_.reset();
    bindings_.reset();
    parameters_.reset();
    vertices_.reset();
    device_ = nullptr;
    format_.clear();
    uploadGeometry_ = true;
    dirty_ = true;
}

bool UI::Detail::PanelRenderer::createResources(QRhiRenderTarget *target) {
    const auto vertexShader = loadShader(QStringLiteral(":/OurPaint/Rhi/panel.vert.qsb"));
    const auto fragmentShader = loadShader(QStringLiteral(":/OurPaint/Rhi/panel.frag.qsb"));
    if (!vertexShader.isValid() || !fragmentShader.isValid()) {
        return false;
    }
    vertices_.reset(device_->newBuffer(QRhiBuffer::Immutable, QRhiBuffer::VertexBuffer, sizeof(Quad)));
    parameters_.reset(device_->newBuffer(QRhiBuffer::Dynamic, QRhiBuffer::UniformBuffer, sizeof(Parameters)));
    if (!vertices_->create() || !parameters_->create()) {
        return false;
    }
    bindings_.reset(device_->newShaderResourceBindings());
    bindings_->setBindings({QRhiShaderResourceBinding::uniformBuffer(0, QRhiShaderResourceBinding::FragmentStage, parameters_.get())});
    if (!bindings_->create()) {
        return false;
    }
    QRhiVertexInputLayout layout;
    layout.setBindings({{sizeof(float) * FLOATS_PER_VERTEX}});
    layout.setAttributes({{0, 0, QRhiVertexInputAttribute::Float4, 0}});
    pipeline_.reset(device_->newGraphicsPipeline());
    pipeline_->setTopology(QRhiGraphicsPipeline::TriangleStrip);
    pipeline_->setShaderStages({{QRhiShaderStage::Vertex, vertexShader}, {QRhiShaderStage::Fragment, fragmentShader}});
    pipeline_->setVertexInputLayout(layout);
    pipeline_->setSampleCount(target->sampleCount());
    pipeline_->setShaderResourceBindings(bindings_.get());
    pipeline_->setRenderPassDescriptor(target->renderPassDescriptor());
    return pipeline_->create();
}

QRhiResourceUpdateBatch *UI::Detail::PanelRenderer::updates() {
    if (!dirty_ && !uploadGeometry_) {
        return nullptr;
    }
    auto *batch = device_->nextResourceUpdateBatch();
    if (uploadGeometry_) {
        const float top = device_->isYUpInNDC() ? 1.f : -1.f;
        const Quad quad{-1, top, 0, 0, -1, -top, 0, 1, 1, top, 1, 0, 1, -top, 1, 1};
        batch->uploadStaticBuffer(vertices_.get(), quad.data());
        uploadGeometry_ = false;
    }
    if (dirty_) {
        const auto &c = surface_.fill;
        const auto a = c.alphaF();
        const Parameters data{{float(surface_.extent.width()), float(surface_.extent.height()), float(surface_.radius), surface_.topOnly ? 1.f : 0.f},
                              {c.redF() * a, c.greenF() * a, c.blueF() * a, a}};
        batch->updateDynamicBuffer(parameters_.get(), 0, sizeof(data), &data);
        dirty_ = false;
    }
    return batch;
}
