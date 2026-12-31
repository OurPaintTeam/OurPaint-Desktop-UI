#pragma once
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

namespace UI::Detail {
inline QString singleLine(QString text) {
    for (const auto separator : {QChar::LineFeed, QChar::CarriageReturn, QChar::LineSeparator, QChar::ParagraphSeparator}) {
        text.replace(separator, QChar::Space);
    }
    return text;
}

class ConsoleInputRange final {
public:
    ConsoleInputRange(const QTextDocument &document, qsizetype promptLength)
        : end_(qMax(0, document.characterCount() - 1)), start_(static_cast<int>(qMin<qsizetype>(end_, document.lastBlock().position() + promptLength))) {}
    int start() const { return start_; }
    int end() const { return end_; }
    int clamp(qint64 position) const { return static_cast<int>(qBound(qint64(start_), position, qint64(end_))); }

    QTextCursor editable(QTextCursor cursor) const {
        if (cursor.selectionEnd() < start_ || (cursor.hasSelection() && cursor.selectionEnd() == start_)) {
            cursor.setPosition(end_);
            return cursor;
        }
        const int first = clamp(cursor.selectionStart());
        const int last = clamp(cursor.selectionEnd());
        cursor.setPosition(first);
        cursor.setPosition(last, QTextCursor::KeepAnchor);
        return cursor;
    }

private:
    int end_;
    int start_;
};
}  // namespace UI::Detail
