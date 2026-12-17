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
        action.key()->setChecked(action.value() == type && action.key()->isVisible() &&
                                 action.key()->isEnabled());
    }
}

bool UI::BaseToolsMenu::containsPrimitive(const PrimitiveType type) const {
    return actions_.values().contains(type);
}

bool UI::BaseToolsMenu::isPrimitiveEnabled(const PrimitiveType type) const {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        if (action.value() == type) {
            return action.key()->isEnabled();
        }
    }
    return false;
}

bool UI::BaseToolsMenu::isPrimitiveVisible(const PrimitiveType type) const {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        if (action.value() == type) {
            return action.key()->isVisible();
        }
    }
    return false;
}

bool UI::BaseToolsMenu::setPrimitiveEnabled(const PrimitiveType type, const bool enabled) {
    for (auto action = actions_.begin(); action != actions_.end(); ++action) {
        if (action.value() == type) {
            action.key()->setEnabled(enabled);
            return true;
        }
    }
    return false;
}

bool UI::BaseToolsMenu::setPrimitiveVisible(const PrimitiveType type, const bool visible) {
    for (auto action = actions_.begin(); action != actions_.end(); ++action) {
        if (action.value() == type) {
            action.key()->setVisible(visible);
            return true;
        }
    }
    return false;
}

bool UI::BaseToolsMenu::hasVisiblePrimitives() const {
    for (QAction *action : actions_.keys()) {
        if (action->isVisible()) {
            return true;
        }
    }
    return false;
}

std::optional<UI::PrimitiveType> UI::BaseToolsMenu::firstVisiblePrimitive() const {
    for (auto action = actions_.cbegin(); action != actions_.cend(); ++action) {
        if (action.key()->isVisible() && action.key()->isEnabled()) {
            return action.value();
        }
    }
    return std::nullopt;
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
