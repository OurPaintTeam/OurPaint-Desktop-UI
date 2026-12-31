#ifndef OURPAINT_UI_RECENTFILESMENU_H
#define OURPAINT_UI_RECENTFILESMENU_H

#include <QStringList>

#include "BaseMenu.h"

class QAction;
class QEvent;
class QShowEvent;
class QFont;

namespace UI {
class ActionSystem;

class RecentFilesMenu final : public BaseMenu {
    Q_OBJECT

public:
    explicit RecentFilesMenu(ActionSystem &actionSystem, QWidget *parent = nullptr);
    void setRecentFiles(const QStringList &fullPaths);
    static QRect popupGeometry(const QRect &available, const QRect &anchor, const QRect &proposed);
    int itemContentWidth(const QFont &font) const;

protected:
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void updateEmptyStateText();

    ActionSystem *actionSystem_{nullptr};
    QAction *emptyStateAction_{nullptr};
    QStringList recentFiles_;
};
}  // namespace UI

#endif  // OURPAINT_UI_RECENTFILESMENU_H
