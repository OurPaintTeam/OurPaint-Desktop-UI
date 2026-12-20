#ifndef OURPAINT_UI_FILEMENU_H
#define OURPAINT_UI_FILEMENU_H

#include <QStringList>
#include <QTimer>

#include "../Actions/ActionSystem.h"
#include "BaseMenu.h"

class QFont;
class QAction;

namespace UI {
class RecentFilesMenu;
class FileMenu final : public BaseMenu {
    Q_OBJECT

public:
    explicit FileMenu(ActionSystem& actionSystem, QWidget* parent = nullptr);
    int itemContentWidth(const QFont& font) const;
    int panelWidth(const QFont& font) const;
    void setRecentFiles(const QStringList& fullPaths);

signals:
    void recentFilesHovered();

private:
    void openRecentFilesMenu();

    QAction* recentFilesAction_{nullptr};
    RecentFilesMenu* recentFilesMenu_{nullptr};
    QTimer recentFilesTimer_;
};
}  // namespace UI

#endif  // OURPAINT_UI_FILEMENU_H
