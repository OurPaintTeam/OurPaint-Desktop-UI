#include <QRhiWidget>
#include <QTimer>

#include "PanelRenderer.h"

namespace {
class NavigationLayer final : public QRhiWidget, public UI::Detail::NavigationLayer {
public:
    explicit NavigationLayer(QWidget *owner) : QRhiWidget(owner) {
        // A single opaque or translucent quad needs only a color attachment.
        setAutoRenderTarget(false);
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setFocusPolicy(Qt::NoFocus);
        lower();
        connect(this, &QRhiWidget::renderFailed, this, &NavigationLayer::fallback);
    }

    ~NavigationLayer() override { releaseResources(); }

    void synchronize(const UI::Detail::NavigationSurface &surface) override {
        if (!active_ || surface == surface_) {
            return;
        }
        surface_ = surface;

        resize(surface.extent);
        update();
    }

    bool active() const override { return active_; }

protected:
    void initialize(QRhiCommandBuffer *) override {
        if (active_ && !prepareTarget()) {
            fallback();
        }
    }

    void render(QRhiCommandBuffer *commands) override {
        if (active_ && !renderer_.render(rhi(), commands, target_.get(), surface_)) {
            fallback();
        }
    }

    void releaseResources() override {
        renderer_.release();
        target_.reset();
        pass_.reset();
        device_ = nullptr;
    }

private:
    bool prepareTarget() {
        auto *device = rhi();
        auto *color = colorTexture();
        if (!device || !color) {
            return false;
        }
        if (device != device_ || format_ != color->format()) {
            releaseResources();
            device_ = device;
            format_ = color->format();
        }
        // A resize can replace the native texture while keeping the QRhiTexture pointer.
        // Reattach it on every initialize(), retaining the compatible pass and pipeline.
        const QRhiTextureRenderTargetDescription description{QRhiColorAttachment(color)};
        target_.reset(device->newTextureRenderTarget(description));
        if (!pass_) {
            pass_.reset(target_->newCompatibleRenderPassDescriptor());
        }
        target_->setRenderPassDescriptor(pass_.get());
        return target_->create() && renderer_.initialize(device, target_.get());
    }
    QRhi *device_{};
    QRhiTexture::Format format_{QRhiTexture::UnknownFormat};
    std::unique_ptr<QRhiRenderPassDescriptor> pass_;
    std::unique_ptr<QRhiTextureRenderTarget> target_;
    UI::Detail::PanelRenderer renderer_;
    void fallback() {
        if (!active_) {
            return;
        }
        active_ = false;
        // Changing visibility inside a render callback could re-enter the backing store.
        QTimer::singleShot(0, this, [this] {
            hide();
            if (auto *owner = parentWidget()) {
                owner->update();
            }
        });
    }

    UI::Detail::NavigationSurface surface_{};
    bool active_{true};
};
}  // namespace

UI::Detail::NavigationLayer *UI::Detail::createNavigationLayer(QWidget *owner) {
    if (qEnvironmentVariableIntValue("OURPAINT_UI_RHI") != 1) {
        return nullptr;
    }
    return new ::NavigationLayer(owner);
}
