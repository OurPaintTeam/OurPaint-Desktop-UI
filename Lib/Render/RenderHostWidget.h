#ifndef OURPAINT_UI_RENDER_RENDERHOSTWIDGET_H
#define OURPAINT_UI_RENDER_RENDERHOSTWIDGET_H

#include <QPointer>
#include "../Widgets/ThemePanelWidget.h"

class QVBoxLayout;
class QWindow;

namespace UI {
    class RenderHostWidget final : public ThemePanelWidget {
        Q_OBJECT

    public:
        explicit RenderHostWidget(QWidget *parent = nullptr);

        // Installing a renderer transfers its ownership to this widget.
        void setQWindowRender(QWindow *renderWindow);
        void clearRender();

    private:
        QPointer<QWidget> renderWidget_;
        QPointer<QWindow> renderWindow_;
    };
}

#endif // OURPAINT_UI_RENDER_RENDERHOSTWIDGET_H
