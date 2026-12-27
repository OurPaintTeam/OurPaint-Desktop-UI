#include "TabStripSlide.h"

#include <QApplication>
#include <QEvent>
#include <QLayout>
#include <QPainter>
#include <QResizeEvent>
#include <QStyle>
#include <cmath>

#include "../../Appearance/Metrics/TabMetrics.h"
#include "../../Appearance/Metrics/TimingMetrics.h"
#include "TabPanelWidget.h"

namespace {
// One short-lived RGBA surface per window. Do not change the embedding application's cache limit.
constexpr int MAX_FRAME_BYTES = 4 * 1024 * 1024;
constexpr int BYTES_PER_PIXEL = 4;
constexpr int MAX_DIMENSION = 16384;

bool invalidatesFrame(QEvent::Type type) {
    switch (type) {
        case QEvent::PaletteChange:
        case QEvent::ApplicationPaletteChange:
        case QEvent::FontChange:
        case QEvent::StyleChange:
        case QEvent::LayoutDirectionChange:
        case QEvent::LanguageChange:
        case QEvent::EnabledChange:
        case QEvent::ScreenChangeInternal:
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
        case QEvent::DevicePixelRatioChange:
#endif
            return true;
        default:
            return false;
    }
}
}  // namespace

UI::TabStripSlide::TabStripSlide(TabPanelWidget *tabs, QWidget *parent)
    : QWidget(parent), tabs_(tabs), slide_(this), visibleHeight_(Metrics::Tabs::DOCUMENT_TABS_HEIGHT) {
    setFixedHeight(visibleHeight_);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    tabs_->setParent(this);
    tabs_->setGeometry(rect());
    tabs_->show();
    tabs_->installEventFilter(this);
    connect(tabs_, &TabPanelWidget::contentsChanged, this, &TabStripSlide::invalidate);
    connect(&slide_, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) { advance(value.toInt()); });
    connect(&slide_, &QVariantAnimation::finished, this, &TabStripSlide::finish);
}

QSize UI::TabStripSlide::frameSizeFor(QSize logical, qreal dpr) {
    if (logical.isEmpty() || !std::isfinite(dpr) || dpr <= 0) {
        return {};
    }
    const auto width = std::ceil(logical.width() * dpr);
    const auto height = std::ceil(logical.height() * dpr);
    if (width > MAX_DIMENSION || height > MAX_DIMENSION || width * height > MAX_FRAME_BYTES / BYTES_PER_PIXEL) {
        return {};
    }
    return {static_cast<int>(width), static_cast<int>(height)};
}

bool UI::TabStripSlide::capture() {
    if (!isVisible() || !tabs_->canSnapshot() || style()->styleHint(QStyle::SH_Widget_Animation_Duration, nullptr, this) <= 0) {
        return false;
    }
    // Complete pending layout before rendering. Never grab the page or its window container.
    if (auto *layout = parentWidget() ? parentWidget()->layout() : nullptr) {
        layout->activate();
    }
    tabs_->setGeometry(rect());
    tabs_->ensurePolished();
    tabs_->layout()->activate();
    const auto scale = tabs_->devicePixelRatioF();
    const auto pixels = frameSizeFor(tabs_->size(), scale);
    if (pixels.isEmpty()) {
        return false;
    }
    QPixmap snapshot(pixels);
    if (snapshot.isNull()) {
        return false;
    }
    snapshot.setDevicePixelRatio(scale);
    snapshot.fill(Qt::transparent);
    tabs_->render(&snapshot);
    frame_.swap(snapshot);
    tabs_->hide();
    return true;
}

void UI::TabStripSlide::setExpanded(bool expanded) {
    if (expanded_ == expanded) {
        return;
    }
    expanded_ = expanded;
    slide_.stop();
    if (!hasSnapshot()) {
        if (expanded_) {
            emit spaceReserved(true);
            tabs_->show();
            show();
        }
        if (!capture()) {
            finish();
            return;
        }
    }
    const int target = expanded_ ? height() : 0;
    if (visibleHeight_ == target) {
        finish();
        return;
    }
    // On reversal, continue from the current clip using the same pixels.
    const int duration = expanded_ ? Metrics::Timing::DOCUMENT_TABS_EXPAND_ANIMATION_MS : Metrics::Timing::DOCUMENT_TABS_COLLAPSE_ANIMATION_MS;
    const int from = visibleHeight_;
    slide_.setDuration(qMax(1, duration * qAbs(target - from) / height()));
    slide_.setEasingCurve(expanded_ ? QEasingCurve::OutCubic : QEasingCurve::InCubic);
    slide_.setStartValue(from);
    slide_.setEndValue(target);
    slide_.start();
}

void UI::TabStripSlide::advance(int visibleHeight) {
    if (!hasSnapshot()) {
        return;
    }
    if (frame_.devicePixelRatio() != devicePixelRatioF()) {
        finish();
        return;
    }
    visibleHeight_ = visibleHeight;
    update();
}

void UI::TabStripSlide::finish() {
    slide_.stop();
    frame_ = QPixmap();
    visibleHeight_ = expanded_ ? height() : 0;
    tabs_->setVisible(expanded_);
    if (!expanded_) {
        hide();
        emit spaceReserved(false);
    }
    update();
}

void UI::TabStripSlide::invalidate() {
    if (hasSnapshot()) {
        finish();
    }
}

void UI::TabStripSlide::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    if (hasSnapshot() && frame_.devicePixelRatio() == devicePixelRatioF()) {
        QPainter painter(this);
        painter.drawPixmap(0, visibleHeight_ - height(), frame_);
    }
}

void UI::TabStripSlide::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    invalidate();
    tabs_->setGeometry(rect());
}

void UI::TabStripSlide::hideEvent(QHideEvent *event) {
    invalidate();
    QWidget::hideEvent(event);
}

void UI::TabStripSlide::changeEvent(QEvent *event) {
    if (invalidatesFrame(event->type())) {
        invalidate();
    }
    QWidget::changeEvent(event);
}

bool UI::TabStripSlide::eventFilter(QObject *watched, QEvent *event) {
    if (watched == tabs_ && invalidatesFrame(event->type())) {
        invalidate();
    }
    return QWidget::eventFilter(watched, event);
}
