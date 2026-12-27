#include "ConsolePanel.h"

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
#include <QToolTip>
#include <QVBoxLayout>

#include "../../Appearance/AppTheme.h"
#include "../../Appearance/Metrics/WorkspaceMetrics.h"
#include "../../Controls/WidgetName.h"
#include "ConsoleInputRange.h"

namespace UI {
class ConsoleTextEdit final : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit ConsoleTextEdit(QWidget *parent = nullptr) : QPlainTextEdit(parent) {
        setFrameShape(QFrame::StyledPanel);
        setLineWrapMode(QPlainTextEdit::NoWrap);
        setBackgroundVisible(true);
        document()->setDocumentMargin(Metrics::Workspace::CONSOLE_EDITOR_PADDING);
        setContextMenuPolicy(Qt::NoContextMenu);
        setAcceptDrops(false);
        setUndoRedoEnabled(false);  // History and prompt changes must never be undone by input shortcuts.
        setActiveTabName(QString());
    }

    void setActiveTabName(const QString &name) {
        const QString newPrompt = name.isEmpty() ? QStringLiteral("> ") : name + QStringLiteral("> ");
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

    void advancePrompt() {
        QTextCursor cursor(document());
        cursor.movePosition(QTextCursor::End);
        const auto format = plainTextCharacterFormat();
        cursor.insertBlock(plainTextBlockFormat(), format);
        cursor.insertText(prompt_, format);
        setTextCursor(cursor);
        ensureCursorVisible();
    }

    void updateTextTheme(const QColor &textColor) {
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

signals:
    void commandEntered(const QString &command);

protected:
    void keyPressEvent(QKeyEvent *event) override {
        const auto range = inputRange();
        const int inputStart = range.start();
        QTextCursor cursor = textCursor();

        if (event->matches(QKeySequence::SelectAll)) {
            cursor.setPosition(inputStart);
            cursor.setPosition(range.end(), QTextCursor::KeepAnchor);
            setTextCursor(cursor);
            event->accept();
            return;
        }

        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            event->accept();
            submitInput(event->isAutoRepeat());
            return;
        }

        if (event->key() == Qt::Key_Home) {
            cursor.setPosition(inputStart, event->modifiers().testFlag(Qt::ShiftModifier) ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
            setTextCursor(cursor);
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_End) {
            cursor.setPosition(range.end(), event->modifiers().testFlag(Qt::ShiftModifier) ? QTextCursor::KeepAnchor : QTextCursor::MoveAnchor);
            setTextCursor(cursor);
            event->accept();
            return;
        }
        if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
            event->accept();
            return;
        }

        cursor = range.editable(cursor);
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

        if (event->key() == Qt::Key_Backspace && !cursor.hasSelection() && cursor.position() == inputStart) {
            event->accept();
            return;
        }

        if (event->matches(QKeySequence::DeleteStartOfWord) && !cursor.hasSelection()) {
            cursor.movePosition(QTextCursor::PreviousWord, QTextCursor::KeepAnchor);
            cursor = range.editable(cursor);
            cursor.removeSelectedText();
            setTextCursor(cursor);
            event->accept();
            return;
        }
        if (event->matches(QKeySequence::InsertParagraphSeparator) || event->matches(QKeySequence::InsertLineSeparator) ||
            event->matches(QKeySequence::DeleteCompleteLine)) {
            event->accept();
            return;
        }
        QPlainTextEdit::keyPressEvent(event);
    }

    void inputMethodEvent(QInputMethodEvent *event) override {
        QTextCursor cursor = inputRange().editable(textCursor());
        setTextCursor(cursor);
        const auto range = inputRange();
        const int base = cursor.selectionStart();
        const auto first = range.clamp(qint64(base) + event->replacementStart());
        const auto last = range.clamp(qint64(base) + event->replacementStart() + qMax(0, event->replacementLength()));
        event->setCommitString(Detail::singleLine(event->commitString()), first - base, last - first);
        QPlainTextEdit::inputMethodEvent(event);
    }

    void insertFromMimeData(const QMimeData *source) override {
        if (!source || !source->hasText()) {
            return;
        }

        QTextCursor cursor = inputRange().editable(textCursor());
        cursor.insertText(Detail::singleLine(source->text()));
        setTextCursor(cursor);
    }

private:
    void submitInput(bool repeat) {
        const auto line = document()->lastBlock().text();
        if (repeat || !line.startsWith(prompt_)) {
            return;
        }
        const auto command = line.sliced(prompt_.size());
        if (!command.trimmed().isEmpty() && !command.contains(QChar::Null)) {
            emit commandEntered(command);
        }
    }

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

    Detail::ConsoleInputRange inputRange() const { return Detail::ConsoleInputRange(*document(), prompt_.size()); }

    QString prompt_;
};
}  // namespace UI

UI::ConsolePanel::ConsolePanel(QWidget *parent) : BaseFramelessPanel(TextId::EditorConsoleTooltip, parent) {
    setWidgetName(*this, WidgetName::ConsolePanel);
    resize(Metrics::Workspace::CONSOLE_PANEL_WIDTH, Metrics::Workspace::CONSOLE_PANEL_MINIMUM_HEIGHT);
    setMinimumSize(Metrics::Workspace::CONSOLE_PANEL_MINIMUM_WIDTH, Metrics::Workspace::CONSOLE_PANEL_MINIMUM_HEIGHT);

    console_ = new ConsoleTextEdit(this);
    connect(console_, &ConsoleTextEdit::commandEntered, this, &ConsolePanel::commandEntered);
    setWidgetName(*console_, WidgetName::Console);
    console_->setProperty("uiConsoleEditor", true);
    console_->setProperty("uiDocumentListScrollArea", true);
    QScrollBar *verticalScrollBar = console_->verticalScrollBar();
    setWidgetName(*verticalScrollBar, WidgetName::ConsoleScrollBar);
    verticalScrollBar->setProperty("uiDocumentListScrollBar", true);
    verticalScrollBar->setProperty("uiConsoleScrollBar", true);
    updateConsolePalette();
    centralLayout()->setContentsMargins(Metrics::Workspace::CONSOLE_EDITOR_INSET, Metrics::Workspace::CONSOLE_EDITOR_INSET,
                                        Metrics::Workspace::CONSOLE_EDITOR_INSET, Metrics::Workspace::CONSOLE_EDITOR_INSET);
    centralLayout()->addWidget(console_);
}

void UI::ConsolePanel::setActiveTabName(const QString &name) const { console_->setActiveTabName(name); }

void UI::ConsolePanel::finishSubmission(const QString &error) {
    if (!error.isEmpty()) {
        QToolTip::showText(console_->viewport()->mapToGlobal(console_->cursorRect().bottomLeft()), error, console_);
        return;
    }
    QToolTip::hideText();
    console_->advancePrompt();
}

void UI::ConsolePanel::changeEvent(QEvent *event) {
    BaseFramelessPanel::changeEvent(event);
    if (event->type() == QEvent::ApplicationPaletteChange || event->type() == QEvent::PaletteChange) {
        updateConsolePalette();
    }
}

void UI::ConsolePanel::updateConsolePalette() const {
    const auto &colors = AppTheme::currentPalette();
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

#include "ConsolePanel.moc"
