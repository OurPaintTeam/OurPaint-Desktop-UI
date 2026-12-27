#include "ActionSystem.h"

#include <QAbstractSpinBox>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
#include <QEvent>
#include <QIcon>
#include <QKeySequence>
#include <QLineEdit>
#include <QList>
#include <QMetaType>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QToolButton>
#include <QWidget>
#include <utility>

#include "../Controls/ObjectName.h"
#include "../Controls/ToolButton.h"
#include "../Controls/WidgetName.h"
#include "../Diagnostics/ApplicationLogger.h"
#include "../Localization/TranslationManager.h"
#include "../Resources/ResourceInitializer.h"

namespace {
class DocumentHistoryAction final : public QAction {
public:
    using QAction::QAction;

protected:
    bool event(QEvent *event) override {
        if (event->type() == QEvent::Shortcut) {
            if (QApplication::activeModalWidget() || QApplication::activePopupWidget()) {
                return true;
            }
            // Native text editing has priority, including focus proxies and editor viewports.
            for (auto *focus = QApplication::focusWidget(); focus; focus = focus->parentWidget()) {
                if (qobject_cast<QLineEdit *>(focus) || qobject_cast<QTextEdit *>(focus) || qobject_cast<QPlainTextEdit *>(focus) ||
                    qobject_cast<QAbstractSpinBox *>(focus)) {
                    return true;
                }
                if (const auto *combo = qobject_cast<QComboBox *>(focus); combo && combo->isEditable()) {
                    return true;
                }
            }
        }
        // Menu/toolbar activation calls QAction::trigger() without a Shortcut event.
        return QAction::event(event);
    }
};

#ifdef Q_OS_LINUX
// An embedded QWindow can hold keyboard focus with no focused QWidget.
constexpr auto SHORTCUT_CONTEXT = Qt::WindowShortcut;

// WSLg can report Cyrillic key symbols without the Latin layout alternatives.
void addRussianShortcut(QList<QKeySequence> &shortcuts, const QKeySequence &sequence) {
    if (sequence.count() != 1 || !sequence[0].keyboardModifiers().testFlag(Qt::ControlModifier)) {
        return;
    }
    constexpr QStringView LATIN = u"QWERTYUIOPASDFGHJKLZXCVBNM";
    constexpr QStringView RUSSIAN =
        u"\u0419\u0426\u0423\u041A\u0415\u041D\u0413\u0428\u0429\u0417"
        u"\u0424\u042B\u0412\u0410\u041F\u0420\u041E\u041B\u0414"
        u"\u042F\u0427\u0421\u041C\u0418\u0422\u042C";
    const auto key = sequence[0].key();
    if (key < Qt::Key_A || key > Qt::Key_Z) {
        return;
    }
    const qsizetype index = LATIN.indexOf(QChar(static_cast<char16_t>(key)));
    if (index >= 0 && index < RUSSIAN.size()) {
        const auto mapped = static_cast<Qt::Key>(RUSSIAN[index].unicode());
        shortcuts.append(QKeySequence(QKeyCombination(sequence[0].keyboardModifiers(), mapped)));
    }
}
#else
constexpr auto SHORTCUT_CONTEXT = Qt::WidgetWithChildrenShortcut;
#endif
}  // namespace

UI::ActionSystem::ActionSystem(QWidget *shortcutScope, QObject *parent, const Scope scope)
    : QObject(parent), shortcutScope_(shortcutScope), sketchConstraintShortcutGroup_(new QActionGroup(this)) {
    assignObjectName(*this, QStringLiteral("ui.actionSystem.window"));
    assignObjectName(*sketchConstraintShortcutGroup_, ObjectName::SKETCH_SHORTCUTS);
    initializeResources();
    createActions(scope);
}

QAction *UI::ActionSystem::action(const ActionId id) const { return actions_.value(id, nullptr); }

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

void UI::ActionSystem::setSnapShortcutsEnabled(const bool enabled) {
    for (QAction *action : std::as_const(snapToolActions_)) {
        action->setEnabled(enabled);
    }
}

void UI::ActionSystem::setSketchConstraintShortcutsEnabled(const bool enabled) {
    // A group preserves explicitly disabled actions across page changes.
    sketchConstraintShortcutGroup_->setEnabled(enabled);
}

void UI::ActionSystem::setConstraintShortcutsEnabled(const bool enabled) { setSnapShortcutsEnabled(enabled); }

void UI::ActionSystem::setSketchingShortcutsEnabled(const bool enabled) { setSketchConstraintShortcutsEnabled(enabled); }

void UI::ActionSystem::setSketchActionsEnabled(const QVector<SketchAction> &actions, const bool enabled) {
    for (const auto &action : actions) {
        if (const auto *constraint = std::get_if<ConstraintType>(&action)) {
            if (auto *shortcut = sketchConstraintActions_.value(*constraint)) {
                shortcut->setEnabled(enabled);
            }
        }
    }
}

void UI::ActionSystem::bindButton(const ActionId id, QToolButton &button) {
    QAction *sharedAction = action(id);
    if (!sharedAction) {
        return;
    }
    const ActionDefinition &definition = actionDefinition(id);
    if (definition.buttonName) {
        if (auto *toolButton = qobject_cast<ToolButton *>(&button); toolButton && toolButton->buttonName() != *definition.buttonName) {
            toolButton->setButtonName(*definition.buttonName);
        }
    }
    button.setDefaultAction(sharedAction);
    button.setProperty("uiActionName", actionObjectName(id));
    button.setProperty("uiActionStyle", definition.styleRole == ActionStyleRole::CompactTopBar ? QStringLiteral("compactTopBar") : QStringLiteral("default"));
    if (definition.textId && !qobject_cast<ToolButton *>(&button)) {
        TranslationManager::instance().registerToolTip(button, *definition.textId);
    }
}

void UI::ActionSystem::renameDocument(const DocumentID documentId, const QString &name) {
    dispatch({ActionId::RenameDocument, DocumentRenamePayload{documentId, name}});
}

void UI::ActionSystem::dispatch(ActionRequest request) {
    if (static_cast<std::size_t>(request.id) >= actionDefinitions().size()) {
        return;
    }
    if (request.id == ActionId::RenameDocument && !std::holds_alternative<DocumentRenamePayload>(request.payload) &&
        !std::holds_alternative<DocumentRenameByPathPayload>(request.payload)) {
        return;
    }
    const auto *tool = std::get_if<SketchAction>(&request.payload);
    if (request.id == ActionId::ActivateSketchAction && (!tool || !isValidSketchAction(*tool))) {
        return;
    }
    if (snapToolForAction(request.id) && !std::holds_alternative<bool>(request.payload)) {
        return;
    }
    const auto &definition = actionDefinition(request.id);
    ApplicationLogger::write(LogLevel::Debug, LogCategory::Input, this, QString::fromLatin1(definition.objectName));
    emit actionRequested(std::move(request));
}

void UI::ActionSystem::createActions(const Scope scope) {
#ifdef OURPAINT_WASM
    static_cast<void>(scope);
#endif
    if (!shortcutScope_) {
        return;
    }
    for (const auto &definition : actionDefinitions()) {
        const auto id = definition.id;
#ifndef OURPAINT_WASM
        if (scope == Scope::LightEditor && snapToolForAction(id)) {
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
        const bool isDocumentHistory = id == ActionId::Undo || id == ActionId::Redo;
        QAction *action = isDocumentHistory ? new DocumentHistoryAction(this) : new QAction(this);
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
            const QKeySequence customShortcut(QString::fromLatin1(definition.customShortcut));
            if (!shortcuts.contains(customShortcut)) {
                shortcuts.append(customShortcut);
            }
        }
        if (!shortcuts.isEmpty()) {
#ifdef Q_OS_LINUX
            const auto originalShortcuts = shortcuts;
            for (const auto &shortcut : originalShortcuts) {
                addRussianShortcut(shortcuts, shortcut);
            }
#endif
            action->setShortcuts(shortcuts);
        }
#ifdef OURPAINT_WASM
        const bool browserShortcut = id == ActionId::CreateDocument || id == ActionId::SaveDocument || id == ActionId::SaveAllDocuments;
        action->setShortcutContext(browserShortcut ? Qt::ApplicationShortcut : Qt::WidgetWithChildrenShortcut);
#else
        action->setShortcutContext(SHORTCUT_CONTEXT);
#endif
        shortcutScope_->addAction(action);
        if (snapToolForAction(id)) {
            action->setCheckable(true);
            action->setAutoRepeat(false);
            snapToolActions_.append(action);
            connect(action, &QAction::triggered, this, [this, id, action](const bool enabled) {
                QWidget *focusWidget = QApplication::focusWidget();
                if (QApplication::activePopupWidget() || qobject_cast<QLineEdit *>(focusWidget) || qobject_cast<QTextEdit *>(focusWidget) ||
                    qobject_cast<QPlainTextEdit *>(focusWidget) || qobject_cast<QAbstractSpinBox *>(focusWidget) || qobject_cast<QComboBox *>(focusWidget)) {
                    action->setChecked(!enabled);
                    return;
                }
                dispatch({id, enabled});
            });
        } else if (id != ActionId::OpenExportMenu && id != ActionId::OpenRecentFilesMenu) {
            connect(action, &QAction::triggered, this, [this, id]() { dispatch({id, {}}); });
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
            action->setShortcutContext(SHORTCUT_CONTEXT);
            action->setAutoRepeat(false);
            shortcutScope_->addAction(action);
            sketchConstraintShortcutGroup_->addAction(action);
            sketchConstraintActions_.insert(constraint, action);
            connect(action, &QAction::triggered, this, [this, constraint]() {
                QWidget *focusWidget = QApplication::focusWidget();
                if (QApplication::activePopupWidget() || qobject_cast<QLineEdit *>(focusWidget) || qobject_cast<QTextEdit *>(focusWidget) ||
                    qobject_cast<QPlainTextEdit *>(focusWidget) || qobject_cast<QAbstractSpinBox *>(focusWidget) || qobject_cast<QComboBox *>(focusWidget)) {
                    return;
                }
                dispatch({ActionId::ActivateSketchAction, SketchAction{constraint}});
            });
        }
    }
}
