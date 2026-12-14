#include "DocumentHistory.h"

#include <Controls/WidgetName.h>
#include <QUndoCommand>
#include <QUndoStack>

AppUI::DocumentHistory::DocumentHistory(QObject *parent) : QObject(parent) {
    UI::assignObjectName(*this, QStringLiteral("app.history"));
}

void AppUI::DocumentHistory::ensureDocument(const UI::DocumentID documentId) {
    if (documentId == 0 || stacks_.value(documentId)) {
        return;
    }

    auto *stack = new QUndoStack(this);
    UI::assignObjectName(*stack, QStringLiteral("app.history.%1").arg(documentId));
    stacks_.insert(documentId, stack);
    revisions_.insert(documentId, 0);
    externalModified_.insert(documentId, false);
    connect(stack, &QUndoStack::indexChanged, this, [this, documentId]() {
        revisions_[documentId] = revisions_.value(documentId) + 1;
        emit stateChanged(documentId);
    });
    connect(stack, &QUndoStack::cleanChanged, this, [this, documentId]() {
        emit stateChanged(documentId);
    });
}

void AppUI::DocumentHistory::removeDocument(const UI::DocumentID documentId) {
    const QPointer<QUndoStack> stack = stacks_.take(documentId);
    revisions_.remove(documentId);
    externalModified_.remove(documentId);
    if (stack) {
        stack->disconnect(this);
        stack->deleteLater();
        emit stateChanged(documentId);
    }
}

AppUI::DocumentHistoryState AppUI::DocumentHistory::state(const UI::DocumentID documentId) const {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (!stack) {
        return {};
    }
    return {stack->canUndo(), stack->canRedo(),
            !stack->isClean() || externalModified_.value(documentId), revisions_.value(documentId)};
}

void AppUI::DocumentHistory::markModified(const UI::DocumentID documentId) {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (!stack) {
        return;
    }
    externalModified_[documentId] = true;
    revisions_[documentId] = revisions_.value(documentId) + 1;
    emit stateChanged(documentId);
}

void AppUI::DocumentHistory::markClean(const UI::DocumentID documentId) {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (stack) {
        const bool externalWasModified = externalModified_.value(documentId);
        const bool stackWasClean = stack->isClean();
        externalModified_[documentId] = false;
        stack->setClean();
        if (externalWasModified && stackWasClean) {
            emit stateChanged(documentId);
        }
    }
}

bool AppUI::DocumentHistory::pushCommand(const UI::DocumentID documentId,
                                         std::unique_ptr<QUndoCommand> command) {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (!stack || !command) {
        return false;
    }

    stack->push(command.release());
    return true;
}

void AppUI::DocumentHistory::undo(const UI::DocumentID documentId) {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (stack && stack->canUndo()) {
        stack->undo();
    }
}

void AppUI::DocumentHistory::redo(const UI::DocumentID documentId) {
    const QPointer<QUndoStack> stack = stacks_.value(documentId);
    if (stack && stack->canRedo()) {
        stack->redo();
    }
}
