#include <QRhiWidget>
#include <QTimer>

#include "PanelRenderer.h"

namespace {
class NavigationLayer final : public QRhiWidget, public UI::Detail::NavigationLayer {
public:
    explicit NavigationLayer(QWidget *owner) : QRhiWidget(owner) {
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
        if (active_ && !renderer_.initialize(rhi(), renderTarget())) {
            fallback();
        }
    }

    void render(QRhiCommandBuffer *commands) override {
        if (active_ && !renderer_.render(rhi(), commands, renderTarget(), surface_)) {
            fallback();
        }
    }

    void releaseResources() override { renderer_.release(); }

private:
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
