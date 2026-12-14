#ifndef OURPAINT_UI_WELCOMEWIDGET_H
#define OURPAINT_UI_WELCOMEWIDGET_H

#include <QWidget>

namespace UI {
    class ActionSystem;
    class WelcomeWidget final : public QWidget {
    public:
        explicit WelcomeWidget(ActionSystem& actions, QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_WELCOMEWIDGET_H
