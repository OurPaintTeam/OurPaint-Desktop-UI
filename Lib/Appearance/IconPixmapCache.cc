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
    auto result = icon.pixmap(logicalSize, dpr, mode, state);
    if (result.isNull()) {
        return {};
    }
    if (tint.isValid() && isLightMask(result.toImage().convertToFormat(QImage::Format_ARGB32))) {
        QPainter painter(&result);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(result.rect(), tint);
    }
    const qint64 bytes = qint64(result.width()) * result.height() * qMax(1, result.depth() / BITS_PER_BYTE);
    if (bytes <= entries_.maxCost()) {
        entries_.insert(key, new QPixmap(result), static_cast<qsizetype>(bytes));
    }
    return result;
}
