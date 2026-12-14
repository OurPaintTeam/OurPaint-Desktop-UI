#ifndef OURPAINT_UI_TOPBARSTART_H
#define OURPAINT_UI_TOPBARSTART_H

#include "WindowTitleBar.h"

class QPaintEvent;

namespace UI {
    class TopBarStart final : public WindowTitleBar {
    public:
        explicit TopBarStart(QWidget *parent = nullptr);

    protected:
        void paintEvent(QPaintEvent *event) override;
    };
}

#endif // OURPAINT_UI_TOPBARSTART_H
