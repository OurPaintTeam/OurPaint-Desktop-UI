#ifndef OURPAINT_UI_FIRSTFRAMEWAITER_H
#define OURPAINT_UI_FIRSTFRAMEWAITER_H

#include <QObject>

class QTimer;
class QWindow;

namespace UI {
class FirstFrameWaiter final : public QObject {
    Q_OBJECT

public:
    explicit FirstFrameWaiter(QObject* parent = nullptr);
    void start(QWindow* render);
    void cancel();
    bool isWaiting() const;

signals:
    void ready();
    void renderDestroyed();

private:
    QTimer* timeout_{nullptr};
};
}  // namespace UI

#endif  // OURPAINT_UI_FIRSTFRAMEWAITER_H
