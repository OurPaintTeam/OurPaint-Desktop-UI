#ifndef OURPAINT_UI_ABOUTAPPLICATIONPANEL_H
#define OURPAINT_UI_ABOUTAPPLICATIONPANEL_H

#include "BaseFramelessPanel.h"

namespace UI {
class AboutApplicationPanel final : public BaseFramelessPanel {
    Q_OBJECT

public:
    explicit AboutApplicationPanel(QWidget *parent = nullptr);
};
}  // namespace UI

#endif  // OURPAINT_UI_ABOUTAPPLICATIONPANEL_H
