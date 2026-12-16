#ifndef OURPAINT_UI_CONSOLEPANEL_H
#define OURPAINT_UI_CONSOLEPANEL_H

#include "BaseFramelessPanel.h"

class QString;
class QEvent;

namespace UI {
    class ConsoleTextEdit;

    class ConsolePanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit ConsolePanel(QWidget *parent = nullptr);
        void setActiveTabName(const QString& name) const;

    protected:
        void changeEvent(QEvent *event) override;

    private:
        void updateConsolePalette() const;

        ConsoleTextEdit *console_{nullptr};
    };
}

#endif // OURPAINT_UI_CONSOLEPANEL_H
