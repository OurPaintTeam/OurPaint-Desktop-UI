#include "ConstructionTreePanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"

#include <QTreeWidget>
#include <QVBoxLayout>

UI::ConstructionTreePanel::ConstructionTreePanel(QWidget *parent)
    : BaseFramelessPanel(TextId::EditorConstructionTreeTooltip, parent) {
    setWidgetName(*this, WidgetName::ConstructionTreePanel);
    resize(Metrics::CONSTRUCTION_TREE_PANEL_WIDTH, Metrics::CONSTRUCTION_TREE_PANEL_HEIGHT);

    auto *tree = new QTreeWidget(this);
    setWidgetName(*tree, WidgetName::ConstructionTree);
    tree->setFrameShape(QFrame::NoFrame);
    tree->setHeaderHidden(true);
    tree->setIndentation(Metrics::CONSTRUCTION_TREE_INDENT);
    centralLayout()->addWidget(tree);
}
