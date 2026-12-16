#include "AboutApplicationPanel.h"

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

#include <QLabel>
#include <QVBoxLayout>

UI::AboutApplicationPanel::AboutApplicationPanel(QWidget *parent)
    : BaseFramelessPanel(TextId::AboutApplication, parent) {
    setWidgetName(*this, WidgetName::AboutApplicationPanel);
    resize(Metrics::ABOUT_PANEL_WIDTH, Metrics::ABOUT_PANEL_HEIGHT);

    auto *taglineLabel = new QLabel;
    setWidgetName(*taglineLabel, WidgetName::AboutApplicationContent);
    taglineLabel->setAlignment(Qt::AlignCenter);
    taglineLabel->setWordWrap(true);
    taglineLabel->setFont(AppTheme::font(TypographyRole::DisplayTitle));
    TranslationManager::instance().registerLabel(*taglineLabel, TextId::AboutApplicationTagline);
    centralLayout()->addWidget(taglineLabel, 1);
}
