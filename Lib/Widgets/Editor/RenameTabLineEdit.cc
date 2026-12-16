#include "RenameTabLineEdit.h"

#include "../../Controls/WidgetName.h"

#include <QFocusEvent>
#include <QKeyEvent>

UI::RenameTabLineEdit::RenameTabLineEdit(QWidget *parent) : QLineEdit(parent) {
    setWidgetName(*this, WidgetName::RenameTabLineEdit);
    setClearButtonEnabled(false);
    setFrame(false);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_TranslucentBackground);
    setAlignment(Qt::AlignCenter);
    setFocusPolicy(Qt::StrongFocus);
    setProperty("uiTransparentRenameInput", true);
    setProperty("uiTransparentControlFrame", true);
    QPalette inputPalette = palette();
    inputPalette.setColor(QPalette::Base, Qt::transparent);
    inputPalette.setColor(QPalette::Window, Qt::transparent);
    setPalette(inputPalette);
    connect(this, &QLineEdit::textChanged, this, [this]() {
        submittedForCurrentFocus_ = false;
    });
}

void UI::RenameTabLineEdit::setCancelOnFocusOut(const bool cancel) {
    cancelOnFocusOut_ = cancel;
}

void UI::RenameTabLineEdit::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        submitCurrentText();
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        submittedForCurrentFocus_ = true;
        emit cancelRequested();
        event->accept();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

void UI::RenameTabLineEdit::focusInEvent(QFocusEvent *event) {
    submittedForCurrentFocus_ = false;
    QLineEdit::focusInEvent(event);
}

void UI::RenameTabLineEdit::focusOutEvent(QFocusEvent *event) {
    QLineEdit::focusOutEvent(event);
    if (cancelOnFocusOut_) {
        submittedForCurrentFocus_ = true;
        emit cancelRequested();
        return;
    }
    submitCurrentText();
    emit cancelRequested();
}

void UI::RenameTabLineEdit::submitCurrentText() {
    if (submittedForCurrentFocus_) {
        return;
    }
    submittedForCurrentFocus_ = true;
    emit submitRequested(text());
}
