#ifndef OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
#define OURPAINT_UI_CONSTRUCTIONTREEPANEL_H

#include "BaseFramelessPanel.h"

class QAbstractItemModel;
class QTreeView;

namespace UI {
class ConstructionTreePanel final : public BaseFramelessPanel {
    Q_OBJECT

public:
    explicit ConstructionTreePanel(QWidget *parent = nullptr);
    void setModel(QAbstractItemModel *model);

private:
    QTreeView *treeView_{nullptr};
};
}  // namespace UI

#endif  // OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
