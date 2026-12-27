#pragma once
#include <QListView>
#include <QPersistentModelIndex>

namespace UI::Detail {
class ProjectListView final : public QListView {
    Q_OBJECT
public:
    explicit ProjectListView(QWidget *parent);
signals:
    void openRequested(QString path);
    void deleteRequested(QString path, QString name);
    void downloadRequested(QString path);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QPersistentModelIndex pressed_;
    QPoint pressPoint_;
};
}  // namespace UI::Detail
