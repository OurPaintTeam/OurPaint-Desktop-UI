#ifndef OURPAINT_DESKTOP_UI_TOOLBARNAVIGATIONWIDGET_H
#define OURPAINT_DESKTOP_UI_TOOLBARNAVIGATIONWIDGET_H

#include <QWidget>

#include "ToolTypes.h"

class QHBoxLayout;
class QPushButton;
class QButtonGroup;

namespace UI {
    class ToolbarNavigationWidget final : public QWidget {
        Q_OBJECT
    public:
        explicit ToolbarNavigationWidget(QWidget* parent = nullptr);

        WorkspaceMode currentMode() const;
        void          setCurrentMode(WorkspaceMode mode);

        QPushButton*  sketchingButton()  const { return sketchingButton_;  }
        QPushButton*  appearanceButton() const { return appearanceButton_; }

        signals:
            void modeChanged(WorkspaceMode mode);

    protected:
        void changeEvent(QEvent* e) override;

    private:
        void setupLayout();
        void setupButtons();
        void translate() const;
        void applyButtonStyles() const;

        QHBoxLayout*   layout_{nullptr};
        QButtonGroup*  group_{nullptr};
        QPushButton*   sketchingButton_{nullptr};
        QPushButton*   appearanceButton_{nullptr};
    };
}
#endif