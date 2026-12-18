#ifndef OURPAINT_UI_BASEFRAMELESSPANEL_H
#define OURPAINT_UI_BASEFRAMELESSPANEL_H

#include "../../Localization/LocalizationTypes.h"
#ifndef OURPAINT_WASM
#include "../../Windows/Chrome/IWindowChrome.h"
#endif

#include <QWidget>

class QByteArray;
class QEvent;
class QLabel;
class QPaintEvent;
class QResizeEvent;
class QToolButton;
class QVBoxLayout;
class QShowEvent;

namespace UI {
#ifndef OURPAINT_WASM
    class FramelessBehavior;
#endif

    class BaseFramelessPanel : public QWidget
#ifndef OURPAINT_WASM
        , public IWindowChrome
#endif
    {
        Q_OBJECT

    public:
        explicit BaseFramelessPanel(TextId title, QWidget *parent = nullptr);
        QVBoxLayout *centralLayout() const;
#ifndef OURPAINT_WASM
        void setResizeEnabled(bool enabled);
        bool isResizeEnabled() const;
        HitTest hitTest(const QPoint& posInWindow) const override;
        void toggleMaximized() override;
        void setMaximizeHovered(bool hovered) override;
        void setMaximizedState(bool isMaximized) override;
#endif

    protected:
        void paintEvent(QPaintEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;
        void showEvent(QShowEvent *event) override;
#ifndef OURPAINT_WASM
        void changeEvent(QEvent *event) override;
        bool nativeEvent(const QByteArray& eventType, void *message, qintptr *result) override;
#endif

    private:
        QWidget *titleBar_{nullptr};
        QLabel *titleLabel_{nullptr};
        QToolButton *closeButton_{nullptr};
        QVBoxLayout *centralLayout_{nullptr};
#ifndef OURPAINT_WASM
        FramelessBehavior *framelessBehavior_{nullptr};
#endif
    };
}

#endif // OURPAINT_UI_BASEFRAMELESSPANEL_H
