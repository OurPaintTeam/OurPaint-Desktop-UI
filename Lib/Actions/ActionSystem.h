#ifndef OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H
#define OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H

#include "ActionCatalog.h"

#include <QHash>
#include <QObject>
#include <QPointer>

class QAction;
class QToolButton;
class QWidget;

namespace UI {
    class ActionSystem final : public QObject {
        Q_OBJECT

    public:
        enum class Scope { Main
#ifndef OURPAINT_WASM
            , LightEditor
#endif
        };

        explicit ActionSystem(QWidget *shortcutScope, QObject *parent = nullptr,
                              Scope scope = Scope::Main);

        QAction *action(ActionId id) const;
        void setEnabled(ActionId id, bool enabled);
        void setActive(ActionId id, bool active);
        void setVisible(ActionId id, bool visible);
        void setConstraintShortcutsEnabled(bool enabled);
        void setSketchingShortcutsEnabled(bool enabled);
        void bindButton(ActionId id, QToolButton& button);
        void renameDocument(DocumentID documentId, const QString& name);
        void dispatch(ActionRequest request);

    signals:
        void actionRequested(UI::ActionRequest request);

    private:
        void createActions(Scope scope);

        QPointer<QWidget> shortcutScope_;
        QHash<ActionId, QAction *> actions_;
        QList<QAction *> constraintOptionActions_;
        QList<QAction *> sketchConstraintActions_;
    };
}

#endif // OURPAINT_UI_ACTIONS_ACTIONSYSTEM_H
