#include "ConstructionTreePanel.h"

#include "../../Models/ConstructionTreeModel.h"
#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"

#include <QAbstractItemView>
#include <QDoubleSpinBox>
#include <QHeaderView>
#include <QModelIndex>
#include <QPalette>
#include <QPainter>
#include <QScrollBar>
#include <QStyle>
#include <QStyledItemDelegate>
#include <QStyleOptionViewItem>
#include <QTreeView>
#include <QVBoxLayout>

namespace {
    constexpr int NUMERIC_EDITOR_DECIMAL_PLACES = 3;
    constexpr double NUMERIC_EDITOR_STEP = 0.1;

    class ConstructionTreeDelegate final : public QStyledItemDelegate {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem& option,
                              const QModelIndex& index) const override {
            const int numericValueKind = index.data(UI::ConstructionTreeModel::NumericValueRole).toInt();
            if (numericValueKind == UI::ConstructionTreeModel::NotNumericValue) {
                return QStyledItemDelegate::createEditor(parent, option, index);
            }

            auto *editor = new QDoubleSpinBox(parent);
            const double minimum = numericValueKind == UI::ConstructionTreeModel::ParameterValue
                                       ? UI::ConstructionTreeModel::MINIMUM_EDITABLE_PARAMETER
                                       : UI::ConstructionTreeModel::MINIMUM_EDITABLE_VALUE;
            editor->setRange(minimum, UI::ConstructionTreeModel::MAXIMUM_EDITABLE_VALUE);
            editor->setDecimals(NUMERIC_EDITOR_DECIMAL_PLACES);
            editor->setSingleStep(NUMERIC_EDITOR_STEP);
            editor->setKeyboardTracking(false);
            return editor;
        }

        void setEditorData(QWidget *editor, const QModelIndex& index) const override {
            auto *numericEditor = qobject_cast<QDoubleSpinBox *>(editor);
            if (!numericEditor) {
                QStyledItemDelegate::setEditorData(editor, index);
                return;
            }
            numericEditor->setValue(index.data(Qt::EditRole).toDouble());
        }

        void setModelData(QWidget *editor, QAbstractItemModel *model,
                          const QModelIndex& index) const override {
            auto *numericEditor = qobject_cast<QDoubleSpinBox *>(editor);
            if (!numericEditor) {
                QStyledItemDelegate::setModelData(editor, model, index);
                return;
            }
            model->setData(index, numericEditor->value(), Qt::EditRole);
        }

        void paint(QPainter *painter, const QStyleOptionViewItem& option,
                   const QModelIndex& index) const override {
            QStyleOptionViewItem styledOption(option);
            initStyleOption(&styledOption, index);
            const auto& colors = UI::AppTheme::currentPalette();
            styledOption.palette.setColor(QPalette::Highlight, colors.surfaceSelected);
            styledOption.palette.setColor(QPalette::HighlightedText, colors.primaryText);
            styledOption.palette.setColor(QPalette::Text, colors.primaryText);
            styledOption.state &= ~QStyle::State_HasFocus;
            if (!(styledOption.state & QStyle::State_Selected) &&
                (styledOption.state & QStyle::State_MouseOver)) {
                styledOption.backgroundBrush = colors.surfaceHover;
            }
            QStyledItemDelegate::paint(painter, styledOption, index);
        }
    };
}

UI::ConstructionTreePanel::ConstructionTreePanel(QWidget *parent)
    : BaseFramelessPanel(TextId::EditorConstructionTreeTooltip, parent) {
    setWidgetName(*this, WidgetName::ConstructionTreePanel);
#ifndef OURPAINT_WASM
    setResizeEnabled(false);
#endif
    setFixedSize(Metrics::CONSTRUCTION_TREE_PANEL_WIDTH, Metrics::CONSTRUCTION_TREE_PANEL_HEIGHT);

    treeView_ = new QTreeView(this);
    setWidgetName(*treeView_, WidgetName::ConstructionTree);
    treeView_->setFrameShape(QFrame::NoFrame);
    treeView_->setHeaderHidden(true);
    treeView_->setIndentation(Metrics::CONSTRUCTION_TREE_INDENT);
    treeView_->setSelectionBehavior(QAbstractItemView::SelectRows);
    treeView_->setSelectionMode(QAbstractItemView::SingleSelection);
    treeView_->setEditTriggers(QAbstractItemView::SelectedClicked | QAbstractItemView::DoubleClicked |
                               QAbstractItemView::EditKeyPressed);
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

    model_ = new ConstructionTreeModel(treeView_);
    treeView_->setModel(model_);
    treeView_->header()->setSectionResizeMode(ConstructionTreeModel::NameColumn,
                                              QHeaderView::Interactive);
    treeView_->header()->resizeSection(ConstructionTreeModel::NameColumn,
                                       Metrics::CONSTRUCTION_TREE_NAME_COLUMN_WIDTH);
    treeView_->header()->setSectionResizeMode(ConstructionTreeModel::ValueColumn, QHeaderView::Stretch);

    for (int row = 0; row < model_->rowCount(); ++row) {
        const QModelIndex sketchIndex = model_->index(row, ConstructionTreeModel::NameColumn);
        treeView_->expand(sketchIndex);
        treeView_->expand(model_->index(ConstructionTreeModel::PrimitivesCategoryRow,
                                       ConstructionTreeModel::NameColumn, sketchIndex));
        treeView_->expand(model_->index(ConstructionTreeModel::ConstraintsCategoryRow,
                                       ConstructionTreeModel::NameColumn, sketchIndex));
    }

    centralLayout()->addWidget(treeView_);
}
