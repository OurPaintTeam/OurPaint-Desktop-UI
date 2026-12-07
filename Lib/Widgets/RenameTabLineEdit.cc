#include "RenameTabLineEdit.h"

#include <QKeyEvent>


UI::RenameTabLineEdit::RenameTabLineEdit(QWidget *parent) : QLineEdit(parent) {
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_TranslucentBackground, true);
    installEventFilter(this);
}


void UI::RenameTabLineEdit::focusOutEvent(QFocusEvent *e) {
    QLineEdit::focusOutEvent(e);
    emit focusLost();
}


void UI::RenameTabLineEdit::keyPressEvent(QKeyEvent *e) {
    if (e->key() == Qt::Key_Escape) {
        e->accept();
        emit escapePressed();
        return;
    }
    QLineEdit::keyPressEvent(e);
}
