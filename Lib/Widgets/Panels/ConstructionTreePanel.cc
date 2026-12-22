#include "ConstructionTreePanel.h"

#include <QAbstractItemView>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QModelIndex>
#include <QPainter>
#include <QPalette>
#include <QPointer>
#include <QScrollBar>
#include <QStyle>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTreeView>
#include <QVBoxLayout>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/WorkspaceMetrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Models/ConstructionTreeModel.h"

namespace {
constexpr int NUMERIC_EDITOR_DECIMAL_PLACES = 3;
constexpr double NUMERIC_EDITOR_STEP = 0.1;

class ConstructionTreeDelegate final : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        if (!qobject_cast<const UI::ConstructionTreeModel *>(index.model())) {
            return QStyledItemDelegate::createEditor(parent, option, index);
        }
        const int numericValueKind = index.data(UI::ConstructionTreeModel::NumericValueRole).toInt();
        if (numericValueKind == UI::ConstructionTreeModel::NotNumericValue) {
            return QStyledItemDelegate::createEditor(parent, option, index);
        }

        auto *editor = new QDoubleSpinBox(parent);
        const double minimum = numericValueKind == UI::ConstructionTreeModel::ParameterValue ? UI::ConstructionTreeModel::MINIMUM_EDITABLE_PARAMETER
                                                                                             : UI::ConstructionTreeModel::MINIMUM_EDITABLE_VALUE;
        editor->setRange(minimum, UI::ConstructionTreeModel::MAXIMUM_EDITABLE_VALUE);
        editor->setDecimals(NUMERIC_EDITOR_DECIMAL_PLACES);
        editor->setSingleStep(NUMERIC_EDITOR_STEP);
        editor->setKeyboardTracking(false);
        return editor;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override {
        auto *numericEditor = qobject_cast<QDoubleSpinBox *>(editor);
        if (!numericEditor) {
            QStyledItemDelegate::setEditorData(editor, index);
            return;
        }
        numericEditor->setValue(index.data(Qt::EditRole).toDouble());
    }

    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override {
        auto *numericEditor = qobject_cast<QDoubleSpinBox *>(editor);
        if (!numericEditor) {
            QStyledItemDelegate::setModelData(editor, model, index);
            return;
        }
        model->setData(index, numericEditor->value(), Qt::EditRole);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        QStyleOptionViewItem styledOption(option);
        initStyleOption(&styledOption, index);
        const auto &colors = UI::AppTheme::currentPalette();
        styledOption.palette.setColor(QPalette::Highlight, colors.surfaceSelected);
        styledOption.palette.setColor(QPalette::HighlightedText, colors.primaryText);
        styledOption.palette.setColor(QPalette::Text, colors.primaryText);
        styledOption.state &= ~QStyle::State_HasFocus;
        if (!(styledOption.state & QStyle::State_Selected) && (styledOption.state & QStyle::State_MouseOver)) {
            styledOption.backgroundBrush = colors.surfaceHover;
        }
        QStyledItemDelegate::paint(painter, styledOption, index);
    }
};
}  // namespace

UI::ConstructionTreePanel::ConstructionTreePanel(QWidget *parent) : BaseFramelessPanel(TextId::EditorConstructionTreeTooltip, parent) {
    setWidgetName(*this, WidgetName::ConstructionTreePanel);
    setResizeEnabled(false);
    setFixedSize(Metrics::Workspace::CONSTRUCTION_TREE_PANEL_WIDTH, Metrics::Workspace::CONSTRUCTION_TREE_PANEL_HEIGHT);

    treeView_ = new QTreeView(this);
    setWidgetName(*treeView_, WidgetName::ConstructionTree);
    treeView_->setFrameShape(QFrame::NoFrame);
    treeView_->setHeaderHidden(true);
    treeView_->setIndentation(Metrics::Workspace::CONSTRUCTION_TREE_INDENT);
    treeView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    treeView_->setSelectionMode(QAbstractItemView::SingleSelection);
    treeView_->setEditTriggers(QAbstractItemView::SelectedClicked | QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    treeView_->setMouseTracking(true);
    treeView_->viewport()->setMouseTracking(true);
    treeView_->setAlternatingRowColors(false);
    treeView_->setAutoFillBackground(false);
    treeView_->viewport()->setAutoFillBackground(false);
    treeView_->setProperty("uiDocumentListScrollArea", true);
    treeView_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    treeView_->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setWidgetName(*treeView_->verticalScrollBar(), WidgetName::ConstructionTreeScrollBar);
    treeView_->verticalScrollBar()->setProperty("uiDocumentListScrollBar", true);
    treeView_->setItemDelegate(new ConstructionTreeDelegate(treeView_));

    centralLayout()->addWidget(treeView_);
}

void UI::ConstructionTreePanel::setModel(QAbstractItemModel *model) {
    if (treeView_->model() == model) {
        return;
    }
    // QAbstractItemView leaves the previous selection model alive for shared views.
    const QPointer<QItemSelectionModel> previous = treeView_->selectionModel();
    treeView_->setModel(model);
    if (previous && previous->parent() == treeView_ && previous != treeView_->selectionModel()) {
        previous->deleteLater();
    }
    if (!model) {
        return;
    }
    if (model->columnCount() >= ConstructionTreeModel::ColumnCount) {
        treeView_->header()->setSectionResizeMode(ConstructionTreeModel::NameColumn, QHeaderView::Interactive);
        treeView_->header()->resizeSection(ConstructionTreeModel::NameColumn, Metrics::Workspace::CONSTRUCTION_TREE_NAME_COLUMN_WIDTH);
        treeView_->header()->setSectionResizeMode(ConstructionTreeModel::ValueColumn, QHeaderView::Stretch);
    }
    treeView_->expandToDepth(Metrics::Workspace::CONSTRUCTION_TREE_DEFAULT_EXPANSION_DEPTH);
}
