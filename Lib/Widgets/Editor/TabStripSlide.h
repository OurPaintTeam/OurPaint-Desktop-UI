#pragma once

#include <QPixmap>
#include <QVariantAnimation>
#include <QWidget>

namespace UI {
class TabPanelWidget;

// This slot stays at full height throughout a slide. The native document is a sibling.
class TabStripSlide final : public QWidget {
    Q_OBJECT

public:
    explicit TabStripSlide(TabPanelWidget *tabs, QWidget *parent = nullptr);
    void setExpanded(bool expanded);
    bool expanded() const { return expanded_; }
    bool hasSnapshot() const { return !frame_.isNull(); }
    static QSize frameSizeFor(QSize logical, qreal dpr);

signals:
    void spaceReserved(bool reserved);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool capture();
    void invalidate();
    void finish();
    void advance(int visibleHeight);

    TabPanelWidget *tabs_;
    QVariantAnimation slide_;
    QPixmap frame_;
    int visibleHeight_{};
    bool expanded_{true};
};
}  // namespace UI
