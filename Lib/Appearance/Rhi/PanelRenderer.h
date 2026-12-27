#ifndef OURPAINT_UI_RHI_PANELRENDERER_H
#define OURPAINT_UI_RHI_PANELRENDERER_H

#include <rhi/qrhi.h>

#include <memory>

#include "../NavigationSurface.h"

namespace UI::Detail {
class PanelRenderer final {
public:
    bool initialize(QRhi *device, QRhiRenderTarget *target);
    bool render(QRhi *device, QRhiCommandBuffer *commands, QRhiRenderTarget *target, const NavigationSurface &surface);
    void release();

private:
    bool createResources(QRhiRenderTarget *target);
    QRhiResourceUpdateBatch *updates();
    NavigationSurface surface_{};
    bool dirty_{true};
    bool uploadGeometry_{true};
    QRhi *device_{};
    QVector<quint32> format_;
    std::unique_ptr<QRhiBuffer> vertices_;
    std::unique_ptr<QRhiBuffer> parameters_;
    std::unique_ptr<QRhiShaderResourceBindings> bindings_;
    std::unique_ptr<QRhiGraphicsPipeline> pipeline_;
};
}  // namespace UI::Detail
#endif
