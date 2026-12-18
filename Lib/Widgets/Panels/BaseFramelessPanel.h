#ifndef OURPAINT_UI_BASEFRAMELESSPANEL_H
#define OURPAINT_UI_BASEFRAMELESSPANEL_H

#include "../../Localization/LocalizationTypes.h"
#include "../../Windows/Chrome/IWindowChrome.h"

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
    class FramelessBehavior;

    class BaseFramelessPanel : public QWidget, public IWindowChrome {
        Q_OBJECT

    public:
        explicit BaseFramelessPanel(TextId title, QWidget *parent = nullptr);
        QVBoxLayout *centralLayout() const;
        void setResizeEnabled(bool enabled);
        bool isResizeEnabled() const;
        HitTest hitTest(const QPoint& posInWindow) const override;
        void toggleMaximized() override;
        void setMaximizeHovered(bool hovered) override;
        void setMaximizedState(bool isMaximized) override;

    protected:
        void paintEvent(QPaintEvent *event) override;
        void resizeEvent(QResizeEvent *event) override;
        void showEvent(QShowEvent *event) override;
        void changeEvent(QEvent *event) override;
        bool nativeEvent(const QByteArray& eventType, void *message, qintptr *result) override;

    private:
        QWidget *titleBar_{nullptr};
        QLabel *titleLabel_{nullptr};
        QToolButton *closeButton_{nullptr};
        QVBoxLayout *centralLayout_{nullptr};
        FramelessBehavior *framelessBehavior_{nullptr};
    };
}

#endif // OURPAINT_UI_BASEFRAMELESSPANEL_H
