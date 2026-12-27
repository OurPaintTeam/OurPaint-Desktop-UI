#include "ProjectListView.h"

#include <QApplication>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QStyledItemDelegate>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/StartPageMetrics.h"
#include "../../Appearance/Metrics/ToolMetrics.h"
#include "../../Controls/ButtonName.h"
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
            icons_.append(QIcon(buttonIconResourcePath(id)));
        }
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const override {
        const int lines = option.fontMetrics.height() + ACTION_GAP + QFontMetrics(AppTheme::font(TypographyRole::ToolTip)).height();
        return {0, DOCUMENT_FILE_INSET_TOP + qMax(lines, DOCUMENT_FILE_ACTION_BUTTON_SIZE) + DOCUMENT_FILE_INSET_BOTTOM + Metrics::Geometry::ITEM_SPACING};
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
        for (int i = 0; i < icons_.size(); ++i) {
            QRect icon(0, 0, DOCUMENT_FILE_ACTION_ICON_SIZE, DOCUMENT_FILE_ACTION_ICON_SIZE);
            icon.moveCenter(row.button(i).center());
            icons_.at(i).paint(painter, icon);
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

void ProjectListView::keyPressEvent(QKeyEvent *event) {
    const auto index = currentIndex();
    if (!index.isValid() || state() == EditingState) {
        QListView::keyPressEvent(event);
        return;
    }
    const auto path = index.data(ProjectListModel::Path).toString();
#ifdef OURPAINT_WASM
    if (event->key() == Qt::Key_D && event->modifiers() == Qt::ControlModifier) {
        emit downloadRequested(path);
        return;
    }
#endif
    switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            emit openRequested(path);
            return;
        case Qt::Key_Delete:
            emit deleteRequested(path, index.data().toString());
            return;
        case Qt::Key_F2:
            edit(index);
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
    const auto path = index.data(ProjectListModel::Path).toString();
    if (action < 0) {
        emit openRequested(path);
    } else if (ACTIONS[action] == ButtonName::EditDocument) {
        edit(index);
    } else if (ACTIONS[action] == ButtonName::DeleteDocument) {
        emit deleteRequested(path, index.data().toString());
    } else {
        emit downloadRequested(path);
    }
}
}  // namespace UI::Detail
