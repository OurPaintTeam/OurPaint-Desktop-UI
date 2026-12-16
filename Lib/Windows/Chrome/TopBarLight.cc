#include "TopBarLight.h"

#include "../../Actions/ActionSystem.h"
#include "../../Appearance/Metrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"

#include <QHBoxLayout>
#include <QToolButton>

UI::TopBarLight::TopBarLight(const DocumentInfo& document, ActionSystem& actions, QWidget *parent)
    : WindowTitleBar(parent) {
    setWidgetName(*this, WidgetName::TopBarLight);
    setTitleText(document.name);

    auto *homeButton = new ToolButton(ButtonName::LightEditorHome, this);
    homeButton->setFixedSize(Metrics::TITLE_BAR_HEIGHT, Metrics::TITLE_BAR_HEIGHT);
    homeButton->setIconSize(QSize(Metrics::ICON_SIZE, Metrics::ICON_SIZE));
    homeButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    homeButton->setFocusPolicy(Qt::NoFocus);
    actions.bindButton(ActionId::ReturnDocumentToMain, *homeButton);
    leftLayout()->setStretch(0, 0);
    leftLayout()->addWidget(homeButton);
}
