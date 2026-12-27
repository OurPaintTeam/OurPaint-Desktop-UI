#include <rhi/qrhi_platform.h>

#include <QApplication>
#include <QFile>
#include <QPainter>
#include <QRhiWidget>
#include <QTest>

#include "Appearance/NavigationSurface.h"
#include "Appearance/Rhi/PanelRenderer.h"

class NavigationLayerTests : public QObject {
    Q_OBJECT
private slots:
    void offscreenPipeline();
    void layerLifecycle();
};

void NavigationLayerTests::offscreenPipeline() {
    QRhiNullInitParams params;
    std::unique_ptr<QRhi> device(QRhi::create(QRhi::Null, &params));
    QVERIFY(device);
    const QSize size(320, 26);
    std::unique_ptr<QRhiTexture> texture(device->newTexture(QRhiTexture::RGBA8, size, 1, QRhiTexture::RenderTarget));
    QVERIFY(texture->create());
    const QRhiTextureRenderTargetDescription description{QRhiColorAttachment(texture.get())};
    std::unique_ptr<QRhiTextureRenderTarget> target(device->newTextureRenderTarget(description));
    std::unique_ptr<QRhiRenderPassDescriptor> pass(target->newCompatibleRenderPassDescriptor());
    target->setRenderPassDescriptor(pass.get());
    QVERIFY(target->create());
    UI::Detail::PanelRenderer renderer;
    UI::Detail::NavigationSurface surface{size, Qt::red, 10, true};
    for (int generation = 0; generation < 2; ++generation) {
        QVERIFY(renderer.initialize(device.get(), target.get()));
        for (int frame = 0; frame < 3; ++frame) {
            QRhiCommandBuffer *commands = nullptr;
            QCOMPARE(device->beginOffscreenFrame(&commands), QRhi::FrameOpSuccess);
            QVERIFY(renderer.render(device.get(), commands, target.get(), surface));
            QCOMPARE(device->endOffscreenFrame(), QRhi::FrameOpSuccess);
            if (frame == 1) {
                surface.topOnly = !surface.topOnly;
            }
        }
        renderer.release();
        QVERIFY(!renderer.render(device.get(), nullptr, target.get(), surface));
    }
    target.reset();
}

void NavigationLayerTests::layerLifecycle() {
    QWidget owner;
    qunsetenv("OURPAINT_UI_RHI");
    QVERIFY(!UI::Detail::createNavigationLayer(&owner));
    QVERIFY(QFile::exists(QStringLiteral(":/OurPaint/Rhi/panel.vert.qsb")));
    QVERIFY(QFile::exists(QStringLiteral(":/OurPaint/Rhi/panel.frag.qsb")));
    qputenv("OURPAINT_UI_RHI", "1");
    auto *layer = UI::Detail::createNavigationLayer(&owner);
    QVERIFY(layer);
    auto *widget = dynamic_cast<QRhiWidget *>(layer);
    QVERIFY(widget);
    QVERIFY(widget->testAttribute(Qt::WA_TransparentForMouseEvents));
    QCOMPARE(widget->focusPolicy(), Qt::NoFocus);
    const bool softwareTest = qEnvironmentVariableIsEmpty("OURPAINT_TEST_RHI_API");
    if (softwareTest) {
        widget->setApi(QRhiWidget::Api::Null);
    } else if (qgetenv("OURPAINT_TEST_RHI_API") == "vulkan") {
        widget->setApi(QRhiWidget::Api::Vulkan);
    }
    UI::Detail::NavigationSurface command{{256, 26}, QColor(Qt::blue), 10, true};
    if (!softwareTest) {
        // Use the window's persistent device for the entire sequence. A hidden widget
        // can acquire a temporary offscreen device on each grab in Qt 6.8.
        owner.resize(400, 80);
        layer->synchronize(command);
        owner.show();
        QVERIFY(QTest::qWaitForWindowExposed(&owner));
        QVERIFY(widget->isVisible());
    }
    for (int i = 0; i < 3; ++i) {
        layer->synchronize(command);
        QCOMPARE(widget->size(), command.extent);
        QVERIFY(layer->active());
        if (!softwareTest) {
            QCoreApplication::processEvents();
            qInfo() << "Readback" << i << command.extent << command.fill << command.topOnly;
            const auto image = widget->grabFramebuffer();
            QVERIFY(layer->active());
            QVERIFY(!image.isNull());
            QCOMPARE(image.size(), command.extent * widget->devicePixelRatioF());
            QCOMPARE(image.pixelColor(image.width() / 2, image.height() / 2), command.fill);
            QCOMPARE(image.pixelColor(0, 0).alpha(), 0);
            QVERIFY((image.pixelColor(0, image.height() - 3).alpha() > 0) == command.topOnly);
        }
        command.extent.rwidth() += 30;
        command.topOnly = !command.topOnly;
        command.fill = i == 0 ? QColor(Qt::green) : QColor(Qt::red);
    }
    // A render failure retires the layer instead of scheduling more frames.
    QVERIFY(QMetaObject::invokeMethod(widget, "renderFailed"));
    QVERIFY(!layer->active());
    QCoreApplication::processEvents();
    QVERIFY(widget->isHidden());
}

QTEST_MAIN(NavigationLayerTests)
#include "NavigationLayerTests.moc"
