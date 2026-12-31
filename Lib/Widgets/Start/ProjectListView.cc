#include "ProjectListView.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QToolTip>

#include "../../Appearance/AppStyle.h"
#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/StartPageMetrics.h"
#include "../../Appearance/Metrics/ToolMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"
#include "ProjectListModel.h"

namespace UI::Detail {
namespace {
using namespace Metrics::StartPage;
constexpr ButtonName ACTIONS[]{
    ButtonName::EditDocument,
    ButtonName::DeleteDocument,
#ifdef OURPAINT_WASM
    ButtonName::DownloadDocument,
#endif
};
constexpr int ACTION_GAP = Metrics::Tools::TOOLBAR_BUTTON_GAP;
constexpr int ADVANCE = DOCUMENT_FILE_ACTION_BUTTON_SIZE + ACTION_GAP;

QString actionLabel(ButtonName id) {
    switch (id) {
        case ButtonName::EditDocument:
            return TranslationManager::translatedText(TextId::EditDocumentTooltip);
        case ButtonName::DeleteDocument:
            return TranslationManager::translatedText(TextId::DeleteDocumentTooltip);
        case ButtonName::DownloadDocument:
            return TranslationManager::translatedText(TextId::FileDownload);
        default:
            return {};
    }
}

struct Row {
    explicit Row(const QRect &rect, const QFontMetrics &font)
        : bounds(rect.adjusted(DOCUMENT_FILE_INSET_LEFT, DOCUMENT_FILE_INSET_TOP, -DOCUMENT_FILE_INSET_RIGHT, -DOCUMENT_FILE_INSET_BOTTOM)),
          name(bounds.left(), bounds.top(),
               qMax(0, bounds.width() - static_cast<int>(std::size(ACTIONS)) * ADVANCE + ACTION_GAP - Metrics::Geometry::ITEM_SPACING), font.height()) {}
    QRect button(int i) const {
        return {bounds.right() + 1 + ACTION_GAP - (static_cast<int>(std::size(ACTIONS)) - i) * ADVANCE, bounds.top(), DOCUMENT_FILE_ACTION_BUTTON_SIZE,
                DOCUMENT_FILE_ACTION_BUTTON_SIZE};
    }
    int hit(const QPoint &point) const {
        for (int i = 0; i < static_cast<int>(std::size(ACTIONS)); ++i) {
            if (button(i).contains(point)) {
                return i;
            }
        }
        return -1;
    }
    QRect bounds;
    QRect name;
};

class ProjectDelegate final : public QStyledItemDelegate {
public:
    explicit ProjectDelegate(QObject *parent) : QStyledItemDelegate(parent) {
        for (const auto id : ACTIONS) {
            icons_.append(buttonIcon(id));
        }
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const override {
        const int lines = option.fontMetrics.height() + ACTION_GAP + QFontMetrics(AppTheme::font(TypographyRole::ToolTip)).height();
        return {0, DOCUMENT_FILE_INSET_TOP + qMax(lines, DOCUMENT_FILE_ACTION_BUTTON_SIZE) + DOCUMENT_FILE_INSET_BOTTOM + Metrics::Geometry::ITEM_SPACING};
    }

    bool helpEvent(QHelpEvent *event, QAbstractItemView *view, const QStyleOptionViewItem &option, const QModelIndex &index) override {
        if (event->type() == QEvent::ToolTip && index.isValid()) {
            const Row row(option.rect, option.fontMetrics);
            const int action = row.hit(event->pos());
            if (action >= 0) {
                QToolTip::showText(event->globalPos(), actionLabel(ACTIONS[action]), view->viewport(), row.button(action));
                return true;
            }
        }
        return QStyledItemDelegate::helpEvent(event, view, option, index);
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        const Row row(option.rect, option.fontMetrics);
        const auto &colors = AppTheme::currentPalette();
        painter->save();
        painter->setClipRect(option.rect, Qt::IntersectClip);
        if (option.state & (QStyle::State_Selected | QStyle::State_MouseOver | QStyle::State_HasFocus)) {
            painter->setPen(Qt::NoPen);
            painter->setRenderHint(QPainter::Antialiasing);
            painter->setBrush(option.state & QStyle::State_Selected ? colors.surfaceSelected : colors.surfaceHover);
            painter->drawRoundedRect(option.rect.adjusted(1, 1, -1, -Metrics::Geometry::ITEM_SPACING), Metrics::Geometry::BUTTON_RADIUS,
                                     Metrics::Geometry::BUTTON_RADIUS);
        }
        painter->setFont(option.font);
        painter->setPen(option.palette.windowText().color());
        if (!(option.state & QStyle::State_Editing)) {
            painter->drawText(row.name, Qt::AlignVCenter | Qt::AlignLeft,
                              option.fontMetrics.elidedText(index.data().toString(), Qt::ElideMiddle, row.name.width()));
        }
        painter->setFont(AppTheme::font(TypographyRole::ToolTip));
        painter->setPen(option.palette.placeholderText().color());
        const QRect path(row.name.left(), row.name.bottom() + 1 + ACTION_GAP, row.name.width(), painter->fontMetrics().height());
        painter->drawText(path, Qt::AlignVCenter | Qt::AlignLeft,
                          painter->fontMetrics().elidedText(index.data(ProjectListModel::Path).toString(), Qt::ElideMiddle, path.width()));
        const auto *style = option.widget ? dynamic_cast<const AppStyle *>(option.widget->style()) : nullptr;
        for (int i = 0; i < icons_.size(); ++i) {
            QRect icon(0, 0, DOCUMENT_FILE_ACTION_ICON_SIZE, DOCUMENT_FILE_ACTION_ICON_SIZE);
            icon.moveCenter(row.button(i).center());
            if (style) {
                style->paintIcon(*painter, icon, icons_.at(i), option.state & QStyle::State_Enabled);
            } else {
                icons_.at(i).paint(painter, icon);
            }
        }
        painter->restore();
    }
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &, const QModelIndex &) const override {
        auto *input = new QLineEdit(parent);
        setWidgetName(*input, WidgetName::DocumentFileNameInput);
        input->setFrame(false);
        input->setAccessibleName(TranslationManager::translatedText(TextId::EditDocumentTooltip));
        return input;
    }
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option, const QModelIndex &) const override {
        editor->setGeometry(Row(option.rect, option.fontMetrics).name);
    }

private:
    QVector<QIcon> icons_;
};
}  // namespace

ProjectListView::ProjectListView(QWidget *parent) : QListView(parent) {
    setItemDelegate(new ProjectDelegate(this));
    setEditTriggers(NoEditTriggers);
    setMouseTracking(true);
    setUniformItemSizes(true);
    setVerticalScrollMode(ScrollPerPixel);
    setSelectionMode(SingleSelection);
    viewport()->setCursor(Qt::PointingHandCursor);
}

void ProjectListView::contextMenuEvent(QContextMenuEvent *event) {
    const bool keyboard = event->reason() == QContextMenuEvent::Keyboard;
    const auto index = keyboard ? currentIndex() : indexAt(event->pos());
    if (!index.isValid() || state() == EditingState) {
        QListView::contextMenuEvent(event);
        return;
    }
    event->accept();
    showActions(index, keyboard ? viewport()->mapToGlobal(visualRect(index).center()) : event->globalPos());
}

void ProjectListView::showActions(const QModelIndex &index, const QPoint &globalPosition) {
    const QPersistentModelIndex target(index);
    setCurrentIndex(index);
    if (!target.isValid()) {
        return;
    }
    auto *menu = new QMenu(this);
    menu->setAccessibleName(target.data().toString());
    connect(menu, &QMenu::aboutToHide, menu, &QObject::deleteLater);
    connect(model(), &QAbstractItemModel::modelAboutToBeReset, menu, &QMenu::close);
    for (const auto id : ACTIONS) {
        menu->addAction(actionLabel(id), this, [this, target, id] {
            if (target.isValid() && target.model() == model()) {
                activateAction(target, id);
            }
        });
    }
    menu->popup(globalPosition);
}

void ProjectListView::activateAction(const QModelIndex &index, ButtonName action) {
    const auto path = index.data(ProjectListModel::Path).toString();
    if (action == ButtonName::EditDocument) {
        edit(index);
    } else if (action == ButtonName::DeleteDocument) {
        emit deleteRequested(path, index.data().toString());
    } else if (action == ButtonName::DownloadDocument) {
        emit downloadRequested(path);
    }
}

void ProjectListView::keyPressEvent(QKeyEvent *event) {
    const auto index = currentIndex();
    if (!index.isValid() || state() == EditingState) {
        QListView::keyPressEvent(event);
        return;
    }
    if (event->key() == Qt::Key_Menu || (event->key() == Qt::Key_F10 && event->modifiers() == Qt::ShiftModifier)) {
        showActions(index, viewport()->mapToGlobal(visualRect(index).center()));
        return;
    }
    const auto path = index.data(ProjectListModel::Path).toString();
#ifdef OURPAINT_WASM
    if (event->key() == Qt::Key_D && event->modifiers() == Qt::ControlModifier) {
        activateAction(index, ButtonName::DownloadDocument);
        return;
    }
#endif
    switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            emit openRequested(path);
            return;
        case Qt::Key_Delete:
            activateAction(index, ButtonName::DeleteDocument);
            return;
        case Qt::Key_F2:
            activateAction(index, ButtonName::EditDocument);
            return;
        default:
            QListView::keyPressEvent(event);
    }
}

void ProjectListView::mousePressEvent(QMouseEvent *event) {
    pressPoint_ = event->position().toPoint();
    pressed_ = indexAt(pressPoint_);
    QListView::mousePressEvent(event);
}

void ProjectListView::mouseReleaseEvent(QMouseEvent *event) {
    const auto point = event->position().toPoint();
    const auto index = pressed_;
    pressed_ = QPersistentModelIndex{};
    QListView::mouseReleaseEvent(event);
    if (event->button() != Qt::LeftButton || !index.isValid() || indexAt(point) != index) {
        return;
    }
    const Row row(visualRect(index), fontMetrics());
    const int action = row.hit(point);
    if (action != row.hit(pressPoint_)) {
        return;
    }
    if (action < 0) {
        emit openRequested(index.data(ProjectListModel::Path).toString());
    } else {
        activateAction(index, ACTIONS[action]);
    }
}
}  // namespace UI::Detail
