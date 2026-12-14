#include "StatisticsWidget.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

#include <QHBoxLayout>
#include <QLabel>

UI::StatisticsWidget::StatisticsWidget(QWidget *parent)
    : ThemePanelWidget(ThemeColorRole::StatisticsBackground, parent) {
    setWidgetName(*this, WidgetName::StatisticsPanel);
    setFixedHeight(Metrics::STATISTICS_PANEL_HEIGHT);

    auto *layout = new QHBoxLayout;
    layout->setContentsMargins(Metrics::TEN_PIXELS, Metrics::ZERO_INSET,
                               Metrics::SIX_PIXELS, Metrics::ZERO_INSET);
    layout->setSpacing(Metrics::FOUR_PIXELS);
    contentLayout()->addLayout(layout);

    auto *dofLabel = new QLabel(this);
    TranslationManager::instance().registerLabel(*dofLabel, TextId::DegreesOfFreedom);
    setWidgetName(*dofLabel, WidgetName::DofLabel);
    dofLabel->setFont(AppTheme::font(TypographyRole::ToolTip));
    layout->addWidget(dofLabel);

    dofValueLabel_ = new QLabel(QStringLiteral("0"), this);
    setWidgetName(*dofValueLabel_, WidgetName::DofValue);
    dofValueLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    layout->addWidget(dofValueLabel_);
    layout->addStretch(1);
}

void UI::StatisticsWidget::setDofValue(const quint64 value) {
    dofValueLabel_->setText(QString::number(value));
}
