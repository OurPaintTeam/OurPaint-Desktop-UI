#include "ProjectListModel.h"

#include "../../Controls/PlainToolTip.h"
#include "../../Localization/TranslationManager.h"

namespace UI::Detail {
int ProjectListModel::rowCount(const QModelIndex &parent) const { return parent.isValid() ? 0 : static_cast<int>(visible_.size()); }

QVariant ProjectListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.model() != this || index.row() >= rowCount()) {
        return {};
    }
    const auto &file = entries_.at(visible_.at(index.row())).file;
    switch (role) {
        case Qt::DisplayRole:
        case Qt::EditRole:
        case Qt::AccessibleTextRole:
            return file.name;
        case Path:
            return file.path;
        case Qt::ToolTipRole:
            return plainToolTip(file.name + QChar::LineFeed + file.path);
        case Qt::AccessibleDescriptionRole: {
            QString description = file.path + QStringLiteral("  F2 ") + TranslationManager::translatedText(TextId::EditDocumentTooltip) +
                                  QStringLiteral("  Del ") + TranslationManager::translatedText(TextId::DeleteDocumentTooltip);
#ifdef OURPAINT_WASM
            description += QStringLiteral("  Ctrl+D ") + TranslationManager::translatedText(TextId::FileDownload);
#endif
            return description + QStringLiteral("  Shift+F10");
        }
        default:
            return {};
    }
}

Qt::ItemFlags ProjectListModel::flags(const QModelIndex &index) const {
    return index.isValid() ? Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsEditable : Qt::NoItemFlags;
}

bool ProjectListModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    const auto path = data(index, Path).toString();
    if (role != Qt::EditRole || path.isEmpty()) {
        return false;
    }
    // The host may reject the rename. Only its response updates the snapshot.
    emit renameRequested(path, value.toString());
    return true;
}

bool ProjectListModel::matchesSnapshot(const QVector<DocumentFileInfo> &entries) const {
    // All positions before next have already matched. Repeated paths keep their first name.
    int next = 0;
    for (const auto &file : entries) {
        if (file.path.isEmpty()) {
            continue;
        }
        const int position = paths_.value(file.path, -1);
        if (position < 0) {
            return false;
        }
        if (position < next) {
            continue;
        }
        if (position != next || entries_.at(position).file.name != file.name) {
            return false;
        }
        ++next;
    }
    return next == entries_.size();
}

void ProjectListModel::replace(const QVector<DocumentFileInfo> &entries) {
    if (matchesSnapshot(entries)) {
        return;
    }
    beginResetModel();
    entries_.clear();
    paths_.clear();
    entries_.reserve(entries.size());
    paths_.reserve(entries.size());
    for (const auto &file : entries) {
        if (file.path.isEmpty() || paths_.contains(file.path)) {
            continue;
        }
        paths_.insert(file.path, static_cast<int>(entries_.size()));
        entries_.append(Entry{file, file.name.toCaseFolded(), file.path.toCaseFolded()});
    }
    rebuild();
    endResetModel();
}

void ProjectListModel::rename(const QString &path, const QString &name) {
    const auto entry = paths_.value(path, -1);
    if (entry < 0 || entries_.at(entry).file.name == name) {
        return;
    }
    const auto key = name.toCaseFolded();
    auto &record = entries_[entry];
    const bool visible = query_.isEmpty() || key.contains(query_) || record.path.contains(query_);
    if (visible != (record.row >= 0)) {
        beginResetModel();
        record.file.name = name;
        record.name = key;
        rebuild();
        endResetModel();
        return;
    }
    record.file.name = name;
    record.name = key;
    if (visible) {
        const auto changed = index(record.row, 0);
        emit dataChanged(changed, changed, {Qt::DisplayRole, Qt::EditRole, Qt::AccessibleTextRole, Qt::ToolTipRole});
    }
}

void ProjectListModel::filter(const QString &query) {
    const auto normalized = query.trimmed().toCaseFolded();
    if (normalized == query_) {
        return;
    }
    beginResetModel();
    query_ = normalized;
    rebuild();
    endResetModel();
}

void ProjectListModel::rebuild() {
    visible_.clear();
    visible_.reserve(entries_.size());
    for (int i = 0; i < entries_.size(); ++i) {
        auto &entry = entries_[i];
        entry.row = -1;
        if (query_.isEmpty() || entry.name.contains(query_) || entry.path.contains(query_)) {
            entry.row = static_cast<int>(visible_.size());
            visible_.append(i);
        }
    }
}

QModelIndex ProjectListModel::indexForPath(const QString &path) const {
    const auto position = paths_.value(path, -1);
    return position < 0 ? QModelIndex{} : index(entries_.at(position).row, 0);
}
}  // namespace UI::Detail
