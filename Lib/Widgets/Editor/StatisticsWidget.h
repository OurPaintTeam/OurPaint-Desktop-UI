#ifndef OURPAINT_UI_STATISTICSWIDGET_H
#define OURPAINT_UI_STATISTICSWIDGET_H

#include "../ThemePanelWidget.h"

class QLabel;

namespace UI {
class StatisticsWidget final : public ThemePanelWidget {
public:
    explicit StatisticsWidget(QWidget *parent = nullptr);
    void setFramePending(bool pending);
    void setDofValue(quint64 value);

private:
    QLabel *pendingLabel_{nullptr};
    quint64 dof_{0};
    QLabel *dofValueLabel_{nullptr};
};
}  // namespace UI

#endif  // OURPAINT_UI_STATISTICSWIDGET_H
