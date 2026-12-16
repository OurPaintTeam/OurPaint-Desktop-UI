#ifndef OURPAINT_UI_WELCOMEWIDGET_H
#define OURPAINT_UI_WELCOMEWIDGET_H

#include <QWidget>

namespace UI {
    class WelcomeWidget final : public QWidget {
    public:
        explicit WelcomeWidget(QWidget *parent = nullptr);
    };
}

#endif // OURPAINT_UI_WELCOMEWIDGET_H
