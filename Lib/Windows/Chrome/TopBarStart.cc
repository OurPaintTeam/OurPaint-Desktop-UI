#include "TopBarStart.h"

#include <QPaintEvent>
#include <QPainter>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"

UI::TopBarStart::TopBarStart(QWidget *parent) : WindowTitleBar(parent) {
    setWidgetName(*this, WidgetName::TopBarStart);
    setStaticTitle(TextId::ApplicationName);
}

void UI::TopBarStart::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter painter(this);
    painter.fillRect(QRect(Metrics::ZERO_INSET, height() - Metrics::ONE_PIXEL, width(), Metrics::ONE_PIXEL), AppTheme::currentPalette().panelBorder);
}
