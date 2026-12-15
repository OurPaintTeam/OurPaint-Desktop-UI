#ifndef OURPAINT_APP_RENDER_GRIDRENDERTHREAD_H
#define OURPAINT_APP_RENDER_GRIDRENDERTHREAD_H

#include <QColor>
#include <QMutex>
#include <QSize>
#include <QSurfaceFormat>
#include <QThread>
#include <QTransform>
#include <QWaitCondition>

class QWindow;

namespace AppUI::Render {
    struct GridFrame final {
        QSize pixelSize;
        QSize logicalSize;
        QTransform gridToScreen;
        QColor background;
        QColor grid;
        double step{1.0};
        bool gridEnabled{true};
    };

    class GridRenderThread final : public QThread {
        Q_OBJECT

    public:
        explicit GridRenderThread(QWindow& surface, QObject *parent = nullptr);
        ~GridRenderThread() override;

        void submitFrame(const GridFrame& frame);
        void stop();

    signals:
        void frameRendered();
        void renderFailed(const QString& message);

    protected:
        void run() override;

    private:
        // The window stops this thread before its native surface is destroyed.
        QWindow& surface_;
        const QSurfaceFormat format_;
        QMutex mutex_;
        QWaitCondition frameAvailable_;
        GridFrame pendingFrame_;
        bool framePending_{false};
        bool stopping_{false};
    };
}

#endif // OURPAINT_APP_RENDER_GRIDRENDERTHREAD_H
