#include "AboutApplicationPanel.h"

#include <QLabel>
#include <QVBoxLayout>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/WorkspaceMetrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

UI::AboutApplicationPanel::AboutApplicationPanel(QWidget *parent) : BaseFramelessPanel(TextId::AboutApplication, parent) {
    setWidgetName(*this, WidgetName::AboutApplicationPanel);
    resize(Metrics::Workspace::ABOUT_PANEL_WIDTH, Metrics::Workspace::ABOUT_PANEL_HEIGHT);

    auto *taglineLabel = new QLabel;
    setWidgetName(*taglineLabel, WidgetName::AboutApplicationContent);
    taglineLabel->setAlignment(Qt::AlignCenter);
    taglineLabel->setWordWrap(true);
    taglineLabel->setFont(AppTheme::font(TypographyRole::DisplayTitle));
    TranslationManager::instance().registerLabel(*taglineLabel, TextId::AboutApplicationTagline);
    centralLayout()->addWidget(taglineLabel, 1);
}
