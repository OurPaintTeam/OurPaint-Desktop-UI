#include "ActionSystem.h"

#include <QAbstractSpinBox>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QComboBox>
#include <QCoreApplication>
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

bool UI::ActionSystem::available(ActionId id) const {
    if (id == ActionId::SaveDocumentAs && currentDocument_ == 0) {
        return false;
    }
    if (!snapContext_ && snapToolForAction(id)) {
        return false;
    }
    const auto doc = documentOverrides_.constFind(currentDocument_);
    const bool fallback = defaults_.value(id, true);
    return doc == documentOverrides_.cend() ? fallback : doc.value().value(id, fallback);
}

void UI::ActionSystem::refreshAvailability(ActionId id) {
    if (auto *target = action(id)) {
        target->setEnabled(available(id));
    }
}

void UI::ActionSystem::setEnabled(const ActionId id, const bool enabled) {
    if (static_cast<std::size_t>(id) >= actionDefinitions().size()) {
        return;
    }
    defaults_.insert(id, enabled);
    // A window-wide update replaces earlier per-document values for this command.
    for (auto &overrides : documentOverrides_) {
        overrides.remove(id);
    }
    refreshAvailability(id);
}

void UI::ActionSystem::activateDocument(DocumentID documentId) {
    currentDocument_ = documentId;
    if (documentId != 0 && !documentOverrides_.contains(documentId)) {
        documentOverrides_.insert(documentId, Availability{});
    }
    // Snapshot the keys, as QAction::changed can synchronously publish new state.
    const auto tracked = defaults_.keys();
    for (const auto id : tracked) {
        refreshAvailability(id);
    }
    if (!defaults_.contains(ActionId::SaveDocumentAs)) {
        refreshAvailability(ActionId::SaveDocumentAs);
    }
}

void UI::ActionSystem::forgetDocument(DocumentID documentId) {
    documentOverrides_.remove(documentId);
    if (currentDocument_ == documentId) {
        activateDocument(0);
    }
}

void UI::ActionSystem::setDocumentEnabled(DocumentID documentId, ActionId id, bool enabled) {
    auto doc = documentOverrides_.find(documentId);
    if (doc == documentOverrides_.end() || static_cast<std::size_t>(id) >= actionDefinitions().size()) {
        return;
    }
    if (!defaults_.contains(id)) {
        defaults_.insert(id, true);
    }
    doc.value().insert(id, enabled);
    if (currentDocument_ == documentId) {
        refreshAvailability(id);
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

void UI::ActionSystem::setUndoRedoShortcutsEnabled(const bool enabled) {
    for (auto it = historyShortcuts_.cbegin(); it != historyShortcuts_.cend(); ++it) {
        if (auto *historyAction = action(it.key())) {
            historyAction->setShortcuts(enabled ? it.value() : QList<QKeySequence>{});
        }
    }
}

void UI::ActionSystem::setSnapShortcutsEnabled(const bool enabled) {
    if (snapContext_ == enabled) {
        return;
    }
    snapContext_ = enabled;
    for (const auto id : std::as_const(snapTools_)) {
        refreshAvailability(id);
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
        if (!isValidSketchAction(action)) {
            continue;
        }
        if (enabled) {
            disabledTools_.removeOne(action);
        } else if (!disabledTools_.contains(action)) {
            disabledTools_.append(action);
        }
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
    const auto history = historyShortcuts_.constFind(id);
    if (definition.textId && history != historyShortcuts_.cend()) {
        TranslationManager::instance().registerToolTip(button, *definition.textId, history.value().constFirst().toString(QKeySequence::NativeText));
    } else if (definition.textId && !qobject_cast<ToolButton *>(&button)) {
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
    // A request from a menu, a file drop or a control can bypass QAction::trigger.
    const auto *target = action(request.id);
    if (!available(request.id) || (target && !target->isEnabled())) {
        return;
    }
    if (request.id == ActionId::RenameDocument && !std::holds_alternative<DocumentRenamePayload>(request.payload) &&
        !std::holds_alternative<DocumentRenameByPathPayload>(request.payload)) {
        return;
    }
    const auto *tool = std::get_if<SketchAction>(&request.payload);
    if (request.id == ActionId::ActivateSketchAction && (!tool || !isValidSketchAction(*tool) || disabledTools_.contains(*tool))) {
        return;
    }
    if (snapToolForAction(request.id) && !std::holds_alternative<bool>(request.payload)) {
        return;
    }
    const auto &definition = actionDefinition(request.id);
    ApplicationLogger::write(LogLevel::Debug, LogCategory::Input, this, QString::fromLatin1(definition.objectName));
    emit actionRequested(std::move(request));
}

namespace {
bool toolInputBlocked() {
    const auto *focus = QApplication::focusWidget();
    return QApplication::activePopupWidget() || qobject_cast<const QLineEdit *>(focus) || qobject_cast<const QTextEdit *>(focus) ||
           qobject_cast<const QPlainTextEdit *>(focus) || qobject_cast<const QAbstractSpinBox *>(focus) || qobject_cast<const QComboBox *>(focus);
}

bool belongsToScope(const UI::ActionDefinition &definition, UI::ActionSystem::Scope scope) {
    if (!definition.textId) {
        return false;
    }
#ifdef OURPAINT_WASM
    static_cast<void>(scope);
    return definition.id != UI::ActionId::SaveDocumentAs;
#else
    using UI::ActionId;
    const auto id = definition.id;
    if (id == ActionId::DownloadDocument || id == ActionId::DownloadAllDocuments) {
        return false;
    }
    if (scope == UI::ActionSystem::Scope::Main) {
        return id != ActionId::ReturnDocumentToMain;
    }
    const bool shortcut = definition.standardShortcut != QKeySequence::UnknownKey || definition.customShortcut;
    return !UI::snapToolForAction(id) && (id == ActionId::ReturnDocumentToMain || shortcut || id == ActionId::OpenRecentFilesMenu);
#endif
}

QList<QKeySequence> shortcutsFor(const UI::ActionDefinition &definition) {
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
#ifdef Q_OS_LINUX
    if (!shortcuts.isEmpty()) {
        const auto originalShortcuts = shortcuts;
        for (const auto &shortcut : originalShortcuts) {
            addRussianShortcut(shortcuts, shortcut);
        }
    }
#endif
    return shortcuts;
}
}  // namespace

void UI::ActionSystem::createActions(const Scope scope) {
    if (!shortcutScope_) {
        return;
    }
    for (const auto &definition : actionDefinitions()) {
        if (belongsToScope(definition, scope)) {
            createAction(definition);
        }
    }
    if (scope == Scope::Main) {
        for (const auto constraint : CONSTRAINT_TYPES) {
            createConstraintShortcut(constraint);
        }
    }
}

void UI::ActionSystem::createAction(const ActionDefinition &definition) {
    const auto id = definition.id;
    auto *action = new QAction(this);
    assignObjectName(*action, actionObjectName(id));
    action->setProperty("uiActionName", QString::fromLatin1(definition.objectName));
    if (definition.buttonName) {
        const QString iconPath = buttonIconResourcePath(*definition.buttonName);
        if (!iconPath.isEmpty()) {
            action->setIcon(QIcon(iconPath));
        }
    }
    const auto shortcuts = shortcutsFor(definition);
    QString shortcutHint;
    if (!shortcuts.isEmpty()) {
        if (id == ActionId::Undo || id == ActionId::Redo) {
            historyShortcuts_.insert(id, shortcuts);
            shortcutHint = shortcuts.constFirst().toString(QKeySequence::NativeText);
        } else {
            action->setShortcuts(shortcuts);
        }
    }
    TranslationManager::instance().registerActionText(*action, *definition.textId, shortcutHint);
#ifdef OURPAINT_WASM
    const bool browserShortcut = id == ActionId::CreateDocument || id == ActionId::SaveDocument || id == ActionId::SaveAllDocuments;
    action->setShortcutContext(browserShortcut ? Qt::ApplicationShortcut : Qt::WidgetWithChildrenShortcut);
#else
    action->setShortcutContext(SHORTCUT_CONTEXT);
#endif
    shortcutScope_->addAction(action);
    connectAction(id, action);
    actions_.insert(id, action);
}

void UI::ActionSystem::connectAction(const ActionId id, QAction *action) {
    if (snapToolForAction(id)) {
        action->setCheckable(true);
        action->setAutoRepeat(false);
        snapTools_.append(id);
        connect(action, &QAction::triggered, this, [this, id, action](const bool enabled) {
            if (toolInputBlocked()) {
                action->setChecked(!enabled);
                return;
            }
            dispatch({id, enabled});
        });
    } else if (id != ActionId::OpenExportMenu && id != ActionId::OpenRecentFilesMenu) {
        connect(action, &QAction::triggered, this, [this, id]() { dispatch({id, {}}); });
    }
}

void UI::ActionSystem::createConstraintShortcut(const ConstraintType constraint) {
    const QKeySequence shortcut = constraintShortcut(constraint);
    if (shortcut.isEmpty()) {
        return;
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
        if (toolInputBlocked()) {
            return;
        }
        dispatch({ActionId::ActivateSketchAction, SketchAction{constraint}});
    });
}
