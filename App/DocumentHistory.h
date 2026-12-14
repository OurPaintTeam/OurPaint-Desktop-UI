#ifndef OURPAINT_APP_DOCUMENTHISTORY_H
#define OURPAINT_APP_DOCUMENTHISTORY_H

#include <Documents/DocumentInfo.h>

#include <QHash>
#include <QObject>
#include <QPointer>

#include <memory>

class QUndoCommand;
class QUndoStack;

namespace AppUI {
    struct DocumentHistoryState final {
        bool canUndo{false};
        bool canRedo{false};
        bool modified{false};
        quint64 revision{0};
    };

    class DocumentHistory final : public QObject {
        Q_OBJECT

    public:
        explicit DocumentHistory(QObject *parent = nullptr);

        void ensureDocument(UI::DocumentID documentId);
        void removeDocument(UI::DocumentID documentId);
        DocumentHistoryState state(UI::DocumentID documentId) const;
        void markModified(UI::DocumentID documentId);
        void markClean(UI::DocumentID documentId);
        bool pushCommand(UI::DocumentID documentId, std::unique_ptr<QUndoCommand> command);
        void undo(UI::DocumentID documentId);
        void redo(UI::DocumentID documentId);

    signals:
        void stateChanged(UI::DocumentID documentId);

    private:
        QHash<UI::DocumentID, QPointer<QUndoStack>> stacks_;
        QHash<UI::DocumentID, quint64> revisions_;
        QHash<UI::DocumentID, bool> externalModified_;
    };
}

#endif // OURPAINT_APP_DOCUMENTHISTORY_H
