#ifndef OURPAINT_UI_THEMEPANELWIDGET_H
#define OURPAINT_UI_THEMEPANELWIDGET_H

#include "../Appearance/AppTheme.h"

#include <QWidget>

class QPaintEvent;
class QVBoxLayout;

namespace UI {
    class ThemePanelWidget : public QWidget {
    public:
        explicit ThemePanelWidget(ThemeColorRole colorRole, QWidget *parent = nullptr);
        QVBoxLayout *contentLayout() const;

    protected:
        void changeEvent(QEvent *event) override;

    private:
        void updateBackground();
        ThemeColorRole colorRole_;
        QVBoxLayout *contentLayout_{nullptr};
    };
}

#endif // OURPAINT_UI_THEMEPANELWIDGET_H
