#include "WelcomeWidget.h"

#include "../../Appearance/Metrics.h"

#include "../../Appearance/AppTheme.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

UI::WelcomeWidget::WelcomeWidget(QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, WidgetName::WelcomePanel);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                               Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    layout->setSpacing(Metrics::START_PAGE_WELCOME_SPACING);
    layout->addStretch(1);
    auto *logo = new QLabel(this);
    assignObjectName(*logo, QStringLiteral("ui.start.welcome.logo"));
    logo->setPixmap(QIcon(buttonIconResourcePath(ButtonName::EditorLogo))
                        .pixmap(QSize(Metrics::START_PAGE_WELCOME_LOGO_SIZE, Metrics::START_PAGE_WELCOME_LOGO_SIZE), devicePixelRatioF()));
    layout->addWidget(logo, 0, Qt::AlignHCenter);
    auto *title = new QLabel(this);
    setWidgetName(*title, WidgetName::WelcomeTitle);
    title->setAlignment(Qt::AlignCenter);
    title->setFont(AppTheme::font(TypographyRole::DisplayTitle));
    TranslationManager::instance().registerLabel(*title, TextId::ApplicationName);
    layout->addWidget(title);
    layout->addStretch(1);
}
