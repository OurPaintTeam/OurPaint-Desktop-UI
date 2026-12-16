#ifndef OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
#define OURPAINT_UI_CONSTRUCTIONTREEPANEL_H

#include "BaseFramelessPanel.h"

class QTreeView;

namespace UI {
    class ConstructionTreeModel;

    class ConstructionTreePanel final : public BaseFramelessPanel {
        Q_OBJECT

    public:
        explicit ConstructionTreePanel(QWidget *parent = nullptr);

    private:
        ConstructionTreeModel *model_{nullptr};
        QTreeView *treeView_{nullptr};
    };
}

#endif // OURPAINT_UI_CONSTRUCTIONTREEPANEL_H
