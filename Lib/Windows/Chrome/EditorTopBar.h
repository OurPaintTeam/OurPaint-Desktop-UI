#ifndef OURPAINT_UI_EDITORTOPBAR_H
#define OURPAINT_UI_EDITORTOPBAR_H

#include "WindowTitleBar.h"
#include "../../Actions/ActionSystem.h"

#include <QString>

class QToolButton;

namespace UI {
    class AboutMenu;
    class ExportMenu;
    class FileMenu;
    class EditorTopBar final : public WindowTitleBar {
        Q_OBJECT

    public:
        explicit EditorTopBar(ActionSystem& actionSystem, QWidget *parent = nullptr);
        void showFileMenu();
        void showAboutMenu();
        void showExportMenu();

    private:
        QToolButton *logoButton_{nullptr};
        QToolButton *fileButton_{nullptr};
        FileMenu *fileMenu_{nullptr};
        ExportMenu *exportMenu_{nullptr};
        AboutMenu *aboutMenu_{nullptr};
    };
}

#endif // OURPAINT_UI_EDITORTOPBAR_H
