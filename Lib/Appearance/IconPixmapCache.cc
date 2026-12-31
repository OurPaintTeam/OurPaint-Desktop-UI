#include "IconPixmapCache.h"

#include <QGuiApplication>
#include <QPainter>
#include <QPalette>
#include <cmath>

namespace {
constexpr int MIN_LIGHT_CHANNEL = 206;
constexpr int MIN_COVERAGE = 32;
constexpr int CHANNEL_TOLERANCE = 8;
constexpr int BITS_PER_BYTE = 8;

bool matchesInk(QRgb pixel, QRgb ink) {
    return qAbs(qRed(pixel) - qRed(ink)) <= CHANNEL_TOLERANCE && qAbs(qGreen(pixel) - qGreen(ink)) <= CHANNEL_TOLERANCE &&
           qAbs(qBlue(pixel) - qBlue(ink)) <= CHANNEL_TOLERANCE;
}

bool isLightMask(const QImage &image) {
    QRgb ink{};
    for (int y = 0; y < image.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const auto pixel = row[x];
            // Almost transparent antialiased edges lose color precision when unpremultiplied.
            if (qAlpha(pixel) < MIN_COVERAGE) {
                continue;
            }
            if (!ink) {
                ink = pixel;
            }
            if (!matchesInk(pixel, ink)) {
                return false;
            }
        }
    }
    return qMin(qRed(ink), qMin(qGreen(ink), qBlue(ink))) >= MIN_LIGHT_CHANNEL;
}
}  // namespace

QPixmap UI::Detail::IconPixmapCache::get(const QIcon &icon, QSize logicalSize, qreal dpr, QIcon::Mode mode, QIcon::State state, const QColor &tint) {
    if (icon.isNull() || logicalSize.isEmpty() || !std::isfinite(dpr) || dpr <= 0) {
        return {};
    }
    const IconPixmapKey key{icon.cacheKey(), QGuiApplication::palette().cacheKey(), logicalSize,   dpr, mode,
                            state,           tint.isValid() ? tint.rgba() : 0,      tint.isValid()};
    if (const auto *cached = entries_.object(key)) {
        return *cached;
    }
    auto result = rasterize(icon, key, tint);
    if (result.isNull()) {
        return {};
    }
    const qint64 bytes = qint64(result.width()) * result.height() * qMax(1, result.depth() / BITS_PER_BYTE);
    if (bytes <= entries_.maxCost()) {
        entries_.insert(key, new QPixmap(result), static_cast<qsizetype>(bytes));
    }
    return result;
}

QPixmap UI::Detail::IconPixmapCache::rasterize(const QIcon &icon, IconPixmapKey key, const QColor &tint) {
    if (!tint.isValid()) {
        return icon.pixmap(key.logicalSize, key.dpr, key.mode, key.state);
    }
    // Declared masks use the original SVG alpha. The style supplies the disabled color.
    // Other QIcon engines can depend on the application palette and mode.
    key.tint = 0;
    if (icon.isMask()) {
        key.palette = 0;
    }
    QPixmap result;
    if (const auto *mask = masks_.object(key)) {
        result = QPixmap::fromImage(mask->convertToFormat(QImage::Format_ARGB32_Premultiplied));
    } else {
        result = icon.pixmap(key.logicalSize, key.dpr, icon.isMask() ? QIcon::Normal : key.mode, key.state);
        if (result.isNull()) {
            return {};
        }
        const auto image = result.toImage();
        if (!icon.isMask() && !isLightMask(image.convertToFormat(QImage::Format_ARGB32))) {
            return result;
        }
        const auto alpha = image.convertToFormat(QImage::Format_Alpha8);
        if (!alpha.isNull() && alpha.sizeInBytes() <= masks_.maxCost()) {
            masks_.insert(key, new QImage(alpha), alpha.sizeInBytes());
        }
    }
    QPainter painter(&result);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(result.rect(), tint);
    painter.end();
    return result;
}
