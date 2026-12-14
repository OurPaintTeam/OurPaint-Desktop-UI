#ifndef OURPAINT_UI_STATISTICSWIDGET_H
#define OURPAINT_UI_STATISTICSWIDGET_H

#include "../ThemePanelWidget.h"

class QLabel;

namespace UI {
    class StatisticsWidget final : public ThemePanelWidget {
    public:
        explicit StatisticsWidget(QWidget *parent = nullptr);
        void setDofValue(quint64 value);

    private:
        QLabel *dofValueLabel_{nullptr};
    };
}

#endif // OURPAINT_UI_STATISTICSWIDGET_H
