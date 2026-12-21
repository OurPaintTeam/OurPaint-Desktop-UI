#ifndef OURPAINT_UI_ACTIONS_ACTIONCATALOG_H
#define OURPAINT_UI_ACTIONS_ACTIONCATALOG_H

#include <QKeySequence>
#include <QString>
#include <optional>
#include <span>

#include "../Controls/ButtonName.h"
#include "../Localization/LocalizationTypes.h"
#include "ActionTypes.h"

namespace UI {
enum class ActionStyleRole { Default, CompactTopBar };

struct ActionDefinition {
    ActionId id;
    const char* objectName;
    std::optional<TextId> textId;
    std::optional<ButtonName> buttonName;
    QKeySequence::StandardKey standardShortcut{QKeySequence::UnknownKey};
    const char* customShortcut{nullptr};
    ActionStyleRole styleRole{ActionStyleRole::Default};
    bool exportAction{false};
};

std::span<const ActionDefinition> actionDefinitions();
const ActionDefinition& actionDefinition(ActionId id);
bool isExportAction(ActionId id);
QString actionObjectName(ActionId id);
QString actionObjectName(const SketchAction& action);
QKeySequence constraintShortcut(ConstraintType constraint);
QString constraintShortcutLabel(ConstraintType constraint);
QKeySequence snapToolShortcut(SnapTool option);
QString snapToolShortcutLabel(SnapTool option);
ActionId actionIdFor(SnapTool option);
std::optional<SnapTool> snapToolForAction(ActionId id);
}  // namespace UI

#endif  // OURPAINT_UI_ACTIONS_ACTIONCATALOG_H
