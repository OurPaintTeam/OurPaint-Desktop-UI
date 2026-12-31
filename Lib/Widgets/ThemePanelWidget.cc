#include "ThemePanelWidget.h"

#include <QEvent>
#include <QVBoxLayout>

#include "../Appearance/Metrics/GeometryMetrics.h"

UI::ThemePanelWidget::ThemePanelWidget(const ThemeColorRole colorRole, QWidget *parent) : QWidget(parent), colorRole_(colorRole) {
    setBackgroundRole(QPalette::Window);
    updateBackground();
    contentLayout_ = new QVBoxLayout(this);
    contentLayout_->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET,
                                       Metrics::Geometry::ZERO_INSET);
    contentLayout_->setSpacing(Metrics::Geometry::ZERO_SPACING);
}

QVBoxLayout *UI::ThemePanelWidget::contentLayout() const { return contentLayout_; }

void UI::ThemePanelWidget::updateBackground() {
    const QColor color = AppTheme::currentPalette().color(colorRole_);
    auto panelPalette = palette();
    setAutoFillBackground(color.alpha() != 0);
    if (panelPalette.color(QPalette::Window) != color) {
        panelPalette.setColor(QPalette::Window, color);
        setPalette(panelPalette);
    }
    update();
}

void UI::ThemePanelWidget::changeEvent(QEvent *event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        updateBackground();
    }
}
