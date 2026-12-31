#ifndef OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H
#define OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H

#include <QHash>
#include <QKeySequence>
#include <QObject>
#include <QPointer>
#include <QVector>

#include "ActionCatalog.h"

class QAction;
class QActionGroup;
class QToolButton;
class QWidget;

namespace UI {
class ActionSystem final : public QObject {
    Q_OBJECT

public:
    enum class Scope {
        Main
#ifndef OURPAINT_WASM
        ,
        LightEditor
#endif
    };

    explicit ActionSystem(QWidget *shortcutScope, QObject *parent = nullptr, Scope scope = Scope::Main);

    QAction *action(ActionId id) const;
    void setEnabled(ActionId id, bool enabled);
    void activateDocument(DocumentID documentId);
    bool tracksDocument(DocumentID id) const { return documentOverrides_.contains(id); }
    void forgetDocument(DocumentID documentId);
    void setDocumentEnabled(DocumentID documentId, ActionId id, bool enabled);
    void setActive(ActionId id, bool active);
    void setVisible(ActionId id, bool visible);
    void setUndoRedoShortcutsEnabled(bool enabled);
    void setSnapShortcutsEnabled(bool enabled);
    void setSketchConstraintShortcutsEnabled(bool enabled);
    void setSketchActionsEnabled(const QVector<SketchAction> &actions, bool enabled);
    void bindButton(ActionId id, QToolButton &button);
    void renameDocument(DocumentID documentId, const QString &name);
    void dispatch(ActionRequest request);

    // Compatibility with the original shortcut API.
    void setConstraintShortcutsEnabled(bool enabled);
    void setSketchingShortcutsEnabled(bool enabled);

signals:
    void actionRequested(UI::ActionRequest request);

private:
    bool available(ActionId id) const;
    void refreshAvailability(ActionId id);
    void createActions(Scope scope);
    void createAction(const ActionDefinition &definition);
    void connectAction(ActionId id, QAction *action);
    void createConstraintShortcut(ConstraintType constraint);

    using Availability = QHash<ActionId, bool>;
    DocumentID currentDocument_{};
    Availability defaults_;
    QHash<DocumentID, Availability> documentOverrides_;
    QVector<SketchAction> disabledTools_;
    bool snapContext_{true};
    QPointer<QWidget> shortcutScope_;
    QHash<ActionId, QAction *> actions_;
    QHash<ActionId, QList<QKeySequence>> historyShortcuts_;
    QList<ActionId> snapTools_;
    QActionGroup *sketchConstraintShortcutGroup_;
    QHash<ConstraintType, QAction *> sketchConstraintActions_;
};
}  // namespace UI

#endif  // OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H
