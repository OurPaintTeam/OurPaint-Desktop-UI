#pragma once

#include <QCache>
#include <QColor>
#include <QIcon>
#include <QPixmap>

namespace UI::Detail {
struct IconPixmapKey {
    qint64 icon;
    qint64 palette;
    QSize logicalSize;
    qreal dpr;
    QIcon::Mode mode;
    QIcon::State state;
    QRgb tint;
    bool recolor;

    bool operator==(const IconPixmapKey &) const = default;
    friend size_t qHash(const IconPixmapKey &key, size_t seed = 0) noexcept {
        return qHashMulti(seed, key.icon, key.palette, key.logicalSize.width(), key.logicalSize.height(), key.dpr, static_cast<int>(key.mode),
                          static_cast<int>(key.state), key.tint, key.recolor);
    }
};

// GUI-thread cache, owned by a style. Cost counts physical pixel data, including DPR.
class IconPixmapCache final {
public:
    static constexpr int DEFAULT_BUDGET = 2 * 1024 * 1024;
    explicit IconPixmapCache(int budget = DEFAULT_BUDGET) : entries_(budget) {}
    QPixmap get(const QIcon &icon, QSize logicalSize, qreal dpr, QIcon::Mode mode, QIcon::State state, const QColor &tint);
    void clear() { entries_.clear(); }
    qsizetype pixelBytes() const { return entries_.totalCost(); }

private:
    QCache<IconPixmapKey, QPixmap> entries_;
};
}  // namespace UI::Detail
