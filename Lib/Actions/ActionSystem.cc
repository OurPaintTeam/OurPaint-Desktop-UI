#include "ActionSystem.h"

#include "../Controls/ToolButton.h"
#include "../Controls/WidgetName.h"
#include "../Diagnostics/ApplicationLogger.h"
#include "../Localization/TranslationManager.h"
#include "../Resources/ResourceInitializer.h"

#include <QAction>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QIcon>
#include <QLineEdit>
#include <QMetaType>
#include <QList>
#include <QKeySequence>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QToolButton>
#include <QWidget>

#include <utility>

UI::ActionSystem::ActionSystem(QWidget *shortcutScope, QObject *parent,
                               const Scope scope)
    : QObject(parent), shortcutScope_(shortcutScope) {
    assignObjectName(*this, QStringLiteral("ui.actionSystem.window"));
    initializeResources();
    createActions(scope);
}

QAction *UI::ActionSystem::action(const ActionId id) const {
    return actions_.value(id, nullptr);
}

void UI::ActionSystem::setEnabled(const ActionId id, const bool enabled) {
    if (QAction *target = action(id)) {
        target->setEnabled(enabled);
    }
}

void UI::ActionSystem::setActive(const ActionId id, const bool active) {
    if (QAction *target = action(id)) {
        target->setCheckable(true);
        target->setChecked(active);
    }
}

void UI::ActionSystem::setVisible(const ActionId id, const bool visible) {
    if (QAction *target = action(id)) {
        target->setVisible(visible);
    }
}

void UI::ActionSystem::setConstraintShortcutsEnabled(const bool enabled) {
    for (QAction *action : std::as_const(constraintOptionActions_)) {
        action->setEnabled(enabled);
    }
}

void UI::ActionSystem::setSketchingShortcutsEnabled(const bool enabled) {
    for (QAction *action : std::as_const(sketchConstraintActions_)) {
        action->setEnabled(enabled);
    }
}

void UI::ActionSystem::bindButton(const ActionId id, QToolButton& button) {
    QAction *sharedAction = action(id);
    if (!sharedAction) {
        return;
    }
    const ActionDefinition& definition = actionDefinition(id);
    if (definition.buttonName) {
        if (auto *toolButton = qobject_cast<ToolButton *>(&button);
            toolButton && toolButton->buttonName() != *definition.buttonName) {
            toolButton->setButtonName(*definition.buttonName);
        }
    }
    button.setDefaultAction(sharedAction);
    button.setProperty("uiActionName", actionObjectName(id));
    button.setProperty("uiActionStyle",
                       definition.styleRole == ActionStyleRole::CompactTopBar
                           ? QStringLiteral("compactTopBar")
                           : QStringLiteral("default"));
    if (definition.textId && !qobject_cast<ToolButton *>(&button)) {
        TranslationManager::instance().registerToolTip(button, *definition.textId);
    }
}

void UI::ActionSystem::renameDocument(const DocumentID documentId, const QString& name) {
    dispatch({ActionId::RenameDocument, DocumentRenamePayload{documentId, name}});
}

void UI::ActionSystem::dispatch(ActionRequest request) {
    if (static_cast<std::size_t>(request.id) >= actionDefinitions().size()) {
        return;
    }
    if (request.id == ActionId::RenameDocument &&
        !std::holds_alternative<DocumentRenamePayload>(request.payload) &&
        !std::holds_alternative<DocumentRenameByPathPayload>(request.payload)) {
        return;
    }
    const auto *tool = std::get_if<SketchAction>(&request.payload);
    if (request.id == ActionId::ActivateSketchAction && (!tool || !isValidSketchAction(*tool))) {
        return;
    }
    if (constraintOptionForAction(request.id) && !std::holds_alternative<bool>(request.payload)) {
        return;
    }
    const auto& definition = actionDefinition(request.id);
    ApplicationLogger::write(LogLevel::Debug, LogCategory::Input, this,
                             QString::fromLatin1(definition.objectName));
    emit actionRequested(std::move(request));
}

void UI::ActionSystem::createActions(const Scope scope) {
#ifdef OURPAINT_WASM
    static_cast<void>(scope);
#endif
    if (!shortcutScope_) {
        return;
    }
    for (const auto& definition : actionDefinitions()) {
        const auto id = definition.id;
#ifndef OURPAINT_WASM
        if (scope == Scope::LightEditor && constraintOptionForAction(id)) {
            continue;
        }
#endif
#ifndef OURPAINT_WASM
        if (id == ActionId::DownloadDocument || id == ActionId::DownloadAllDocuments) {
            continue;
        }
#endif
#ifdef OURPAINT_WASM
        if (!definition.textId) {
#else
        const bool shortcut = definition.standardShortcut != QKeySequence::UnknownKey || definition.customShortcut;
        const bool sharedMenu = id == ActionId::OpenRecentFilesMenu;
        const bool home = id == ActionId::ReturnDocumentToMain;
        if (!definition.textId || (scope == Scope::Main ? home : !home && !shortcut && !sharedMenu)) {
#endif
            continue;
        }
        auto *action = new QAction(this);
        assignObjectName(*action, actionObjectName(id));
        action->setProperty("uiActionName", QString::fromLatin1(definition.objectName));
        if (definition.buttonName) {
            const QString iconPath = buttonIconResourcePath(*definition.buttonName);
            if (!iconPath.isEmpty()) {
                action->setIcon(QIcon(iconPath));
            }
        }
        TranslationManager::instance().registerActionText(*action, *definition.textId);
        QList<QKeySequence> shortcuts;
        if (definition.standardShortcut != QKeySequence::UnknownKey) {
            shortcuts.append(QKeySequence(definition.standardShortcut));
        }
        if (definition.customShortcut) {
            const QKeySequence customShortcut(
                QString::fromLatin1(definition.customShortcut));
            if (!shortcuts.contains(customShortcut)) {
                shortcuts.append(customShortcut);
            }
        }
        if (!shortcuts.isEmpty()) {
            action->setShortcuts(shortcuts);
        }
#ifdef OURPAINT_WASM
        const bool browserShortcut =
            id == ActionId::CreateDocument || id == ActionId::SaveDocument ||
            id == ActionId::SaveAllDocuments;
        action->setShortcutContext(browserShortcut ? Qt::ApplicationShortcut
                                                     : Qt::WidgetWithChildrenShortcut);
#else
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
#endif
        shortcutScope_->addAction(action);
        if (constraintOptionForAction(id)) {
            action->setCheckable(true);
            action->setAutoRepeat(false);
            constraintOptionActions_.append(action);
            connect(action, &QAction::triggered, this, [this, id, action](const bool enabled) {
                QWidget *focusWidget = QApplication::focusWidget();
                if (QApplication::activePopupWidget() || qobject_cast<QLineEdit *>(focusWidget) ||
                    qobject_cast<QTextEdit *>(focusWidget) || qobject_cast<QPlainTextEdit *>(focusWidget) ||
                    qobject_cast<QAbstractSpinBox *>(focusWidget) || qobject_cast<QComboBox *>(focusWidget)) {
                    action->setChecked(!enabled);
                    return;
                }
                dispatch({id, enabled});
            });
        } else if (id != ActionId::OpenExportMenu && id != ActionId::OpenRecentFilesMenu) {
            connect(action, &QAction::triggered, this, [this, id]() {
                dispatch({id, {}});
            });
        }
        actions_.insert(id, action);
    }

    if (scope == Scope::Main) {
        for (const ConstraintType constraint : CONSTRAINT_TYPES) {
            const QKeySequence shortcut = constraintShortcut(constraint);
            if (shortcut.isEmpty()) {
                continue;
            }
            auto *action = new QAction(this);
            const QString name = actionObjectName(SketchAction{constraint});
            assignObjectName(*action, name + QStringLiteral(".shortcut"));
            action->setProperty("uiActionName", name);
            action->setShortcut(shortcut);
            action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
            action->setAutoRepeat(false);
            shortcutScope_->addAction(action);
            sketchConstraintActions_.append(action);
            connect(action, &QAction::triggered, this, [this, constraint]() {
                QWidget *focusWidget = QApplication::focusWidget();
                if (QApplication::activePopupWidget() || qobject_cast<QLineEdit *>(focusWidget) ||
                    qobject_cast<QTextEdit *>(focusWidget) || qobject_cast<QPlainTextEdit *>(focusWidget) ||
                    qobject_cast<QAbstractSpinBox *>(focusWidget) || qobject_cast<QComboBox *>(focusWidget)) {
                    return;
                }
                dispatch({ActionId::ActivateSketchAction, SketchAction{constraint}});
            });
        }
    }
}
