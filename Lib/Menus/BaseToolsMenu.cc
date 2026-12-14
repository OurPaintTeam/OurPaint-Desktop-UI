#include "BaseToolsMenu.h"

#include "../Controls/SketchToolTypes.h"
#include "../Controls/WidgetName.h"
#include "../Resources/ResourceInitializer.h"

#include <QAction>
#include <QEvent>
#include <QIcon>

UI::BaseToolsMenu::BaseToolsMenu(const QList<PrimitiveType>& tools, QWidget *parent) : BaseMenu(parent) {
    initializeResources();
    setWidgetName(*this, WidgetName::BaseToolsMenu);

    for (const PrimitiveType type : tools) {
        auto *action = addAction(QIcon(iconResourcePath(type)), displayName(type));
        assignObjectName(*action, objectNameFor(type));
        action->setToolTip(displayName(type));
        action->setCheckable(true);
        actions_.insert(action, type);
        connect(action, &QAction::triggered, this, [this, type]() {
            setCurrentPrimitive(type);
            hide();
            emit primitiveSelected(type);
        });
    }
}

void UI::BaseToolsMenu::setCurrentPrimitive(const PrimitiveType type) {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        action.key()->setChecked(action.value() == type);
    }
}

bool UI::BaseToolsMenu::containsPrimitive(const PrimitiveType type) const {
    return actions_.values().contains(type);
}

void UI::BaseToolsMenu::changeEvent(QEvent *event) {
    BaseMenu::changeEvent(event);
    if (event->type() != QEvent::LanguageChange) {
        return;
    }
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        action.key()->setText(displayName(action.value()));
        action.key()->setToolTip(displayName(action.value()));
    }
}
