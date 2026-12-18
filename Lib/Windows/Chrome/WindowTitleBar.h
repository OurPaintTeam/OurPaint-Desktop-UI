#ifndef OURPAINT_UI_WINDOWTITLEBAR_H
#define OURPAINT_UI_WINDOWTITLEBAR_H

#ifndef OURPAINT_WASM
#include "IWindowChrome.h"
#endif

#include <QWidget>
#include <QString>

class QLabel;
class QHBoxLayout;
class QSpacerItem;

namespace UI {
#ifndef OURPAINT_WASM
    class ToolButton;
#endif
    enum class TextId;

    class WindowTitleBar : public QWidget
#ifndef OURPAINT_WASM
        , public IWindowChrome
#endif
    {
    public:
        explicit WindowTitleBar(QWidget *parent = nullptr);

#ifndef OURPAINT_WASM
        HitTest hitTest(const QPoint& posInWindow) const override;
        void toggleMaximized() override;
        void setMaximizeHovered(bool hovered) override;
        void setMaximizedState(bool maximized) override;
#endif

    protected:
#ifndef OURPAINT_WASM
        void mouseDoubleClickEvent(QMouseEvent *event) override;
#endif
        void showEvent(QShowEvent *event) override;
        void hideEvent(QHideEvent *event) override;
        QHBoxLayout *leftLayout() const;
        QHBoxLayout *rightLayout() const;
        void setLeftLayoutExpanding(bool expanding);
        void clearTitle();
        void setStaticTitle(TextId textId);
        void setTitleText(const QString& title);

    private:
        QHBoxLayout *leftLayout_{nullptr};
        QHBoxLayout *rightLayout_{nullptr};
        QHBoxLayout *mainLayout_{nullptr};
        QSpacerItem *leftSpacer_{nullptr};
        QLabel *title_{nullptr};
#ifndef OURPAINT_WASM
        ToolButton *maximizeButton_;
#endif
        QMetaObject::Connection titleConnection_;
        bool followsWindowTitle_{true};
    };
}

#endif // OURPAINT_UI_WINDOWTITLEBAR_H
