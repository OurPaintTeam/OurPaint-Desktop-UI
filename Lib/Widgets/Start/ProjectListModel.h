#pragma once
#include <QAbstractListModel>
#include <QHash>

#include "../../Documents/DocumentFileInfo.h"

namespace UI::Detail {
class ProjectListModel final : public QAbstractListModel {
    Q_OBJECT
public:
    using QAbstractListModel::QAbstractListModel;
    enum Role { Path = Qt::UserRole + 1 };
    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    void replace(const QVector<DocumentFileInfo> &entries);
    void rename(const QString &path, const QString &name);
    void filter(const QString &query);
    QModelIndex indexForPath(const QString &path) const;
    bool empty() const { return entries_.isEmpty(); }
    bool contains(const QString &path) const { return paths_.contains(path); }
signals:
    void renameRequested(QString path, QString name);

private:
    struct Entry {
        DocumentFileInfo file;
        QString name;
        QString path;
        int row{-1};
    };
    bool matchesSnapshot(const QVector<DocumentFileInfo> &entries) const;
    void rebuild();
    QVector<Entry> entries_;
    QHash<QString, int> paths_;
    QVector<int> visible_;
    QString query_;
};
}  // namespace UI::Detail
