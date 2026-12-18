#ifndef OURPAINT_UI_EDITORTOPBAR_H
#define OURPAINT_UI_EDITORTOPBAR_H

#include "WindowTitleBar.h"
#include "../../Actions/ActionSystem.h"

#include <QHash>
#include <QPointer>
#include <QString>

class QToolButton;
class QMenu;

namespace UI {
    class AboutMenu;
    class ExportMenu;
    class FileMenu;
    class ResponsiveToolStrip;
    class EditorTopBar final : public WindowTitleBar {
        Q_OBJECT

    public:
        explicit EditorTopBar(ActionSystem& actionSystem, QWidget *parent = nullptr);
        void showFileMenu();
        void setRecentFiles(const QStringList& fullPaths);
        void showAboutMenu();
        void setActionVisible(ActionId actionId, bool visible);
        void setMenuEnabled(ActionId menuAction, bool enabled);
        void setMenuVisible(ActionId menuAction, bool visible);

    signals:
        void recentFilesHovered();

    private:
        QMenu *menuForAction(ActionId menuAction) const;

        ActionSystem *actionSystem_{nullptr};
        ResponsiveToolStrip *leftToolStrip_{nullptr};
        QHash<ActionId, QPointer<QToolButton>> toolbarButtons_;
        QToolButton *logoButton_{nullptr};
        QToolButton *fileButton_{nullptr};
        FileMenu *fileMenu_{nullptr};
        ExportMenu *exportMenu_{nullptr};
        AboutMenu *aboutMenu_{nullptr};
    };
}

#endif // OURPAINT_UI_EDITORTOPBAR_H
