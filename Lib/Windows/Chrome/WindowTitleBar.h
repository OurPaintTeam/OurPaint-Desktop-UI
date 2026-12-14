#ifndef OURPAINT_UI_WINDOWTITLEBAR_H
#define OURPAINT_UI_WINDOWTITLEBAR_H

#include "IWindowChrome.h"

#include <QWidget>
#include <QString>

class QLabel;
class QHBoxLayout;
class QSpacerItem;

namespace UI {
    class ToolButton;
    enum class TextId;

    class WindowTitleBar : public QWidget, public IWindowChrome {
    public:
        explicit WindowTitleBar(QWidget *parent = nullptr);

        HitTest hitTest(const QPoint& posInWindow) const override;
        void toggleMaximized() override;
        void setMaximizeHovered(bool hovered) override;
        void setMaximizedState(bool maximized) override;

    protected:
        void mousePressEvent(QMouseEvent *event) override;
        void mouseDoubleClickEvent(QMouseEvent *event) override;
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
        ToolButton *maximizeButton_;
        QMetaObject::Connection titleConnection_;
        bool followsWindowTitle_{true};
    };
}

#endif // OURPAINT_UI_WINDOWTITLEBAR_H
