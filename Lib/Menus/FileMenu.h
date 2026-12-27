#ifndef OURPAINT_UI_FILEMENU_H
#define OURPAINT_UI_FILEMENU_H

#include <QFont>
#include <QStringList>
#include <QTimer>
#include <optional>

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
    struct TextColumns {
        int labelWidth{};
        int shortcutWidth{};
    };
    TextColumns textColumns(const QFont& font) const;
    int itemContentWidth(const QFont& font) const;
    int panelWidth(const QFont& font) const;
    void setRecentFiles(const QStringList& fullPaths);

signals:
    void recentFilesHovered();

protected:
    bool event(QEvent* event) override;

private:
    void openRecentFilesMenu();

    struct Measurements {
        QFont font;
        int dpi;
        qreal scale;
        TextColumns columns;
    };
    mutable std::optional<Measurements> measurements_;
    QAction* recentFilesAction_{nullptr};
    RecentFilesMenu* recentFilesMenu_{nullptr};
    QTimer recentFilesTimer_;
};
}  // namespace UI

#endif  // OURPAINT_UI_FILEMENU_H
