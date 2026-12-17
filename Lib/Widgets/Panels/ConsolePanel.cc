#include "ConsolePanel.h"

#include "../../Appearance/Metrics.h"
#include "../../Appearance/AppTheme.h"
#include "../../Controls/WidgetName.h"

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMimeData>
#include <QPalette>
#include <QPlainTextEdit>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextBlockFormat>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QVBoxLayout>

namespace UI {
    class ConsoleTextEdit final : public QPlainTextEdit {
    public:
        explicit ConsoleTextEdit(QWidget *parent = nullptr)
            : QPlainTextEdit(parent) {
            setFrameShape(QFrame::StyledPanel);
            setLineWrapMode(QPlainTextEdit::NoWrap);
            setBackgroundVisible(true);
            document()->setDocumentMargin(Metrics::CONSOLE_EDITOR_PADDING);
            setContextMenuPolicy(Qt::NoContextMenu);
            setAcceptDrops(false);
            setActiveTabName(QString());
        }

        void setActiveTabName(const QString& name) {
            const QString newPrompt = name.isEmpty() ? QStringLiteral("> ")
                                                     : name + QStringLiteral("> ");
            if (newPrompt == prompt_) {
                return;
            }

            const QTextBlock lastBlock = document()->lastBlock();
            QTextCursor cursor(document());
            cursor.setPosition(lastBlock.position());
            cursor.setBlockFormat(plainTextBlockFormat());
            cursor.setPosition(lastBlock.position() + prompt_.size(), QTextCursor::KeepAnchor);
            cursor.insertText(newPrompt, plainTextCharacterFormat());
            prompt_ = newPrompt;
            moveCursor(QTextCursor::End);
        }

        void updateTextTheme(const QColor& textColor) {
            QTextCharFormat characterFormat = plainTextCharacterFormat();
            characterFormat.setForeground(textColor);
            QTextCursor documentCursor(document());
            documentCursor.select(QTextCursor::Document);
            documentCursor.mergeCharFormat(characterFormat);

            QTextBlockFormat blockFormat;
            blockFormat.setBackground(Qt::NoBrush);
            for (QTextBlock block = document()->begin(); block.isValid(); block = block.next()) {
                QTextCursor blockCursor(block);
                blockCursor.mergeBlockFormat(blockFormat);
            }

            QTextCursor cursor = textCursor();
            cursor.mergeCharFormat(characterFormat);
            setTextCursor(cursor);
            setCurrentCharFormat(characterFormat);
        }

    protected:
        void keyPressEvent(QKeyEvent *event) override {
            const int inputStart = currentInputStart();
            QTextCursor cursor = textCursor();

            if (event->matches(QKeySequence::SelectAll)) {
                cursor.setPosition(inputStart);
                cursor.setPosition(documentEnd(), QTextCursor::KeepAnchor);
                setTextCursor(cursor);
                event->accept();
                return;
            }

            if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
                moveCursor(QTextCursor::End);
                cursor = textCursor();
                const QTextBlockFormat blockFormat = plainTextBlockFormat();
                const QTextCharFormat characterFormat = plainTextCharacterFormat();
                QTextCursor currentBlockCursor = cursor;
                currentBlockCursor.movePosition(QTextCursor::StartOfBlock);
                currentBlockCursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
                currentBlockCursor.mergeCharFormat(characterFormat);
                currentBlockCursor.setBlockFormat(blockFormat);
                cursor.setBlockFormat(blockFormat);
                cursor.insertBlock(blockFormat, characterFormat);
                cursor.insertText(prompt_, characterFormat);
                setTextCursor(cursor);
                ensureCursorVisible();
                event->accept();
                return;
            }

            if (event->key() == Qt::Key_Home) {
                cursor.setPosition(inputStart, event->modifiers().testFlag(Qt::ShiftModifier)
                                                   ? QTextCursor::KeepAnchor
                                                   : QTextCursor::MoveAnchor);
                setTextCursor(cursor);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_End) {
                cursor.setPosition(documentEnd(), event->modifiers().testFlag(Qt::ShiftModifier)
                                                      ? QTextCursor::KeepAnchor
                                                      : QTextCursor::MoveAnchor);
                setTextCursor(cursor);
                event->accept();
                return;
            }
            if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
                event->accept();
                return;
            }

            cursor = editableCursor(cursor, inputStart);
            setTextCursor(cursor);

            if (event->matches(QKeySequence::Copy)) {
                copy();
                event->accept();
                return;
            }
            if (event->matches(QKeySequence::Cut)) {
                if (cursor.hasSelection()) {
                    QApplication::clipboard()->setText(cursor.selectedText());
                    cursor.removeSelectedText();
                    setTextCursor(cursor);
                }
                event->accept();
                return;
            }
            if (event->matches(QKeySequence::Paste)) {
                insertFromMimeData(QApplication::clipboard()->mimeData());
                event->accept();
                return;
            }

            if (event->key() == Qt::Key_Backspace && !cursor.hasSelection() &&
                cursor.position() == inputStart) {
                event->accept();
                return;
            }

            QPlainTextEdit::keyPressEvent(event);
        }

        void inputMethodEvent(QInputMethodEvent *event) override {
            QTextCursor cursor = editableCursor(textCursor(), currentInputStart());
            setTextCursor(cursor);
            QPlainTextEdit::inputMethodEvent(event);
        }

        void insertFromMimeData(const QMimeData *source) override {
            if (!source || !source->hasText()) {
                return;
            }

            QTextCursor cursor = editableCursor(textCursor(), currentInputStart());
            QString pastedText = source->text();
            pastedText.replace(QChar::LineFeed, QChar::Space);
            pastedText.replace(QChar::CarriageReturn, QChar::Space);
            cursor.insertText(pastedText);
            setTextCursor(cursor);
        }

    private:
        QTextCharFormat plainTextCharacterFormat() const {
            QTextCharFormat format;
            format.setBackground(Qt::NoBrush);
            format.setForeground(palette().color(QPalette::Text));
            return format;
        }

        QTextBlockFormat plainTextBlockFormat() const {
            QTextBlockFormat format;
            format.setBackground(Qt::NoBrush);
            return format;
        }

        int documentEnd() const {
            return qMax(0, document()->characterCount() - 1);
        }

        int currentInputStart() const {
            return document()->lastBlock().position() + prompt_.size();
        }

        QTextCursor editableCursor(QTextCursor cursor, const int inputStart) const {
            const int end = documentEnd();
            if (!cursor.hasSelection()) {
                if (cursor.position() < inputStart || cursor.position() > end) {
                    cursor.setPosition(end);
                }
                return cursor;
            }

            const int selectionStart = qMin(cursor.anchor(), cursor.position());
            const int selectionEnd = qMax(cursor.anchor(), cursor.position());
            if (selectionEnd <= inputStart) {
                cursor.setPosition(end);
                return cursor;
            }

            cursor.setPosition(qMax(selectionStart, inputStart));
            cursor.setPosition(qMin(selectionEnd, end), QTextCursor::KeepAnchor);
            return cursor;
        }

        QString prompt_;
    };
}

UI::ConsolePanel::ConsolePanel(QWidget *parent)
    : BaseFramelessPanel(TextId::EditorConsoleTooltip, parent) {
    setWidgetName(*this, WidgetName::ConsolePanel);
    resize(Metrics::CONSOLE_PANEL_WIDTH, Metrics::CONSOLE_PANEL_MINIMUM_HEIGHT);
    setMinimumSize(Metrics::CONSOLE_PANEL_MINIMUM_WIDTH, Metrics::CONSOLE_PANEL_MINIMUM_HEIGHT);

    console_ = new ConsoleTextEdit(this);
    setWidgetName(*console_, WidgetName::Console);
    console_->setProperty("uiConsoleEditor", true);
    console_->setProperty("uiDocumentListScrollArea", true);
    QScrollBar *verticalScrollBar = console_->verticalScrollBar();
    setWidgetName(*verticalScrollBar, WidgetName::ConsoleScrollBar);
    verticalScrollBar->setProperty("uiDocumentListScrollBar", true);
    verticalScrollBar->setProperty("uiConsoleScrollBar", true);
    updateConsolePalette();
    centralLayout()->setContentsMargins(Metrics::CONSOLE_EDITOR_INSET,
                                        Metrics::CONSOLE_EDITOR_INSET,
                                        Metrics::CONSOLE_EDITOR_INSET,
                                        Metrics::CONSOLE_EDITOR_INSET);
    centralLayout()->addWidget(console_);
}

void UI::ConsolePanel::setActiveTabName(const QString& name) const {
    console_->setActiveTabName(name);
}

void UI::ConsolePanel::changeEvent(QEvent *event) {
    BaseFramelessPanel::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::PaletteChange) {
        updateConsolePalette();
    }
}

void UI::ConsolePanel::updateConsolePalette() const {
    const auto& colors = AppTheme::currentPalette();
    QPalette palette = console_->palette();
    palette.setColor(QPalette::Base, colors.mainWidgetBackground);
    palette.setColor(QPalette::Window, colors.mainWidgetBackground);
    palette.setColor(QPalette::Midlight, colors.panelBorder);
    palette.setColor(QPalette::Text, colors.primaryText);
    palette.setColor(QPalette::WindowText, colors.primaryText);
    palette.setColor(QPalette::Highlight, colors.accent);
    palette.setColor(QPalette::HighlightedText, colors.highlightedText);
    console_->setPalette(palette);

    QPalette viewportPalette = console_->viewport()->palette();
    viewportPalette.setColor(QPalette::Base, colors.mainWidgetBackground);
    viewportPalette.setColor(QPalette::Window, colors.mainWidgetBackground);
    console_->viewport()->setPalette(viewportPalette);
    console_->viewport()->setAutoFillBackground(true);
    console_->updateTextTheme(colors.primaryText);
}
