#include "WelcomeWidget.h"

#include <QIcon>
#include <QLabel>
#include <QVBoxLayout>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/StartPageMetrics.h"
#include "../../Controls/ButtonName.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

UI::WelcomeWidget::WelcomeWidget(QWidget *parent) : QWidget(parent) {
    setWidgetName(*this, WidgetName::WelcomePanel);
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET, Metrics::Geometry::ZERO_INSET);
    layout->setSpacing(Metrics::StartPage::START_PAGE_WELCOME_SPACING);
    layout->addStretch(1);
    auto *logo = new QLabel(this);
    assignObjectName(*logo, QStringLiteral("ui.start.welcome.logo"));
    logo->setPixmap(
        QIcon(buttonIconResourcePath(ButtonName::EditorLogo))
            .pixmap(QSize(Metrics::StartPage::START_PAGE_WELCOME_LOGO_SIZE, Metrics::StartPage::START_PAGE_WELCOME_LOGO_SIZE), devicePixelRatioF()));
    layout->addWidget(logo, 0, Qt::AlignHCenter);
    auto *title = new QLabel(this);
    setWidgetName(*title, WidgetName::WelcomeTitle);
    title->setAlignment(Qt::AlignCenter);
    title->setFont(AppTheme::font(TypographyRole::DisplayTitle));
    TranslationManager::instance().registerLabel(*title, TextId::ApplicationName);
    layout->addWidget(title);
    layout->addStretch(1);
}
