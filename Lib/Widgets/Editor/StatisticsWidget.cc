#include "StatisticsWidget.h"

#include <QHBoxLayout>
#include <QLabel>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WorkspaceMetrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/TranslationManager.h"

UI::StatisticsWidget::StatisticsWidget(QWidget *parent) : ThemePanelWidget(ThemeColorRole::StatisticsBackground, parent) {
    setWidgetName(*this, WidgetName::StatisticsPanel);
    setFixedHeight(Metrics::Workspace::STATISTICS_PANEL_HEIGHT);

    auto *layout = new QHBoxLayout;
    layout->setContentsMargins(Metrics::Geometry::TEN_PIXELS, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::SIX_PIXELS, Metrics::Geometry::ZERO_INSET);
    layout->setSpacing(Metrics::Geometry::FOUR_PIXELS);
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
    pendingLabel_ = new QLabel(this);
    assignObjectName(*pendingLabel_, QStringLiteral("ui.status.waitForFrame"));
    pendingLabel_->setFont(AppTheme::font(TypographyRole::ToolTip));
    TranslationManager::instance().registerLabel(*pendingLabel_, TextId::WaitingForFrame);
    pendingLabel_->hide();
    layout->addWidget(pendingLabel_);
}

void UI::StatisticsWidget::setFramePending(bool pending) { pendingLabel_->setVisible(pending); }

void UI::StatisticsWidget::setDofValue(const quint64 value) {
    if (dof_ != value) {
        dof_ = value;
        dofValueLabel_->setText(QString::number(value));
    }
}
