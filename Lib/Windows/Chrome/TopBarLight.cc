#include "TopBarLight.h"

#include <QHBoxLayout>
#include <QToolButton>

#include "../../Actions/ActionSystem.h"
#include "../../Appearance/Metrics/GeometryMetrics.h"
#include "../../Appearance/Metrics/WindowMetrics.h"
#include "../../Controls/ToolButton.h"
#include "../../Controls/WidgetName.h"

UI::TopBarLight::TopBarLight(const DocumentInfo& document, ActionSystem& actions, QWidget* parent) : WindowTitleBar(parent) {
    setWidgetName(*this, WidgetName::TopBarLight);
    setTitleText(document.name);

    auto* homeButton = new ToolButton(ButtonName::LightEditorHome, this);
    homeButton->setFixedSize(Metrics::Window::TITLE_BAR_HEIGHT, Metrics::Window::TITLE_BAR_HEIGHT);
    homeButton->setIconSize(QSize(Metrics::Geometry::ICON_SIZE, Metrics::Geometry::ICON_SIZE));
    homeButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    homeButton->setFocusPolicy(Qt::NoFocus);
    actions.bindButton(ActionId::ReturnDocumentToMain, *homeButton);
    leftLayout()->setStretch(0, 0);
    leftLayout()->addWidget(homeButton);
}
