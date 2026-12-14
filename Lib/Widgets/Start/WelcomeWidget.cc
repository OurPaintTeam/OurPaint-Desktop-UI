#include "WelcomeWidget.h"

#include "../../Appearance/Metrics.h"

#include "../../Actions/ActionSystem.h"
#include "../../Appearance/AppTheme.h"
#include "../../Controls/WidgetName.h"
#include "../../Localization/LocalizationTypes.h"
#include "../../Localization/TranslationManager.h"

#include <QIcon>
#include <QLabel>
#include <QToolButton>
#include <QVBoxLayout>

UI::WelcomeWidget::WelcomeWidget(ActionSystem& actions, QWidget *parent) : QWidget(parent) {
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
    layout->addSpacing(Metrics::START_PAGE_WELCOME_LOGO_GAP);
    auto *commands = new QWidget(this);
    commands->setMaximumWidth(Metrics::START_PAGE_WELCOME_COMMANDS_WIDTH);
    auto *buttons = new QVBoxLayout(commands);
    buttons->setContentsMargins(Metrics::ZERO_INSET, Metrics::ZERO_INSET,
                               Metrics::ZERO_INSET, Metrics::ZERO_INSET);
    buttons->setSpacing(Metrics::START_PAGE_WELCOME_BUTTON_SPACING);
    constexpr int ACTION_NAME_SUFFIX_SECTION = 2;
    for (const auto id : {ActionId::CreateDocument, ActionId::OpenDocumentFile}) {
        auto *button = new QToolButton(commands);
        actions.bindButton(id, *button);
        assignObjectName(*button, QStringLiteral("ui.start.") + actionObjectName(id).section('.', ACTION_NAME_SUFFIX_SECTION));
        button->setProperty("uiWelcomeAction", true);
        button->setProperty("uiPrimary", id == ActionId::CreateDocument);
        button->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        button->setFixedHeight(Metrics::START_PAGE_WELCOME_BUTTON_HEIGHT);
        button->setToolButtonStyle(Qt::ToolButtonTextOnly);
        buttons->addWidget(button);
    }
    auto *row = new QHBoxLayout;
    row->addStretch(1);
    row->addWidget(commands, Metrics::START_PAGE_WELCOME_COMMANDS_STRETCH);
    row->addStretch(1);
    layout->addLayout(row);
    layout->addStretch(1);
}
