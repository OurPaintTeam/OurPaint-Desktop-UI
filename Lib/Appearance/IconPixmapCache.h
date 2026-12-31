#pragma once

#include <QCache>
#include <QColor>
#include <QIcon>
#include <QImage>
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
    explicit IconPixmapCache(int budget = DEFAULT_BUDGET) : masks_(budget / BYTES_PER_PAIR), entries_(budget - masks_.maxCost()) {}
    QPixmap get(const QIcon &icon, QSize logicalSize, qreal dpr, QIcon::Mode mode, QIcon::State state, const QColor &tint);
    void clear() {
        masks_.clear();
        entries_.clear();
    }
    void paletteChanged() { entries_.clear(); }
    qsizetype pixelBytes() const { return masks_.totalCost() + entries_.totalCost(); }

private:
    // Reserve one byte of alpha for every four bytes of finished color.
    static constexpr int BYTES_PER_PAIR = 5;
    QPixmap rasterize(const QIcon &icon, IconPixmapKey key, const QColor &tint);
    QCache<IconPixmapKey, QImage> masks_;
    QCache<IconPixmapKey, QPixmap> entries_;
};
}  // namespace UI::Detail
