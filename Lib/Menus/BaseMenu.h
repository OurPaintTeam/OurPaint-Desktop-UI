#ifndef OURPAINT_UI_BASEMENU_H
#define OURPAINT_UI_BASEMENU_H

#include <QMenu>

namespace UI {
class BaseMenu : public QMenu {
public:
    explicit BaseMenu(QWidget *parent = nullptr);
};
}  // namespace UI

#endif  // OURPAINT_UI_BASEMENU_H
