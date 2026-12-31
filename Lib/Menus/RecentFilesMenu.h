#ifndef OURPAINT_UI_RECENTFILESMENU_H
#define OURPAINT_UI_RECENTFILESMENU_H

#include <QFont>
#include <QStringList>
#include <optional>

#include "BaseMenu.h"

class QAction;
class QEvent;
class QShowEvent;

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
    bool event(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void updateEmptyStateText();

    struct Measurements {
        QFont font;
        int dpi;
        qreal scale;
        int width;
    };
    mutable std::optional<Measurements> measurements_;
    ActionSystem *actionSystem_{nullptr};
    QAction *emptyStateAction_{nullptr};
    QStringList recentFiles_;
};
}  // namespace UI

#endif  // OURPAINT_UI_RECENTFILESMENU_H
