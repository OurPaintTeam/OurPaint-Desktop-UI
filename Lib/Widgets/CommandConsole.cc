#include "CommandConsole.h"

#include <QEvent>
#include <QFontMetrics>
#include <QIcon>
#include <QKeyEvent>
#include <QPainter>
#include <QPushButton>
#include <QResizeEvent>
#include <QStyle>

namespace {
    constexpr int kHeight       = 32;
    constexpr int kButtonSide   = 25;
    constexpr int kButtonMargin = 4;
    constexpr int kLeftPadding  = 10;
}

UI::CommandConsole::CommandConsole(QWidget* parent)
    : QLineEdit(parent),
      button_(new QPushButton(this)) {

    setObjectName(QStringLiteral("CommandConsole"));
    setFixedHeight(kHeight);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_StyledBackground, true);

    setTextMargins(kLeftPadding, 0,
                   kButtonSide + 2 * kButtonMargin, 0);

    button_->setObjectName(QStringLiteral("CommandEnter"));
    button_->setIcon(QIcon(QStringLiteral(":/Assets/icons/console/enter.ico")));
    button_->setIconSize(QSize(kButtonSide, kButtonSide));
    button_->setFixedSize(kButtonSide + 2 * kButtonMargin,
                          kButtonSide + 2 * kButtonMargin);
    button_->setCursor(Qt::PointingHandCursor);
    button_->setFocusPolicy(Qt::NoFocus);

    connect(button_, &QPushButton::clicked,         this, &CommandConsole::submit);
    connect(this,    &QLineEdit::returnPressed,     this, &CommandConsole::submit);
    connect(this,    &QLineEdit::textChanged,       this, &CommandConsole::updateAutocomplete);

    setCommands({QStringLiteral("help"), QStringLiteral("exit"),
                 QStringLiteral("open"), QStringLiteral("save"),
                 QStringLiteral("undo"), QStringLiteral("redo")});

    translate();
    positionButton();
}

void UI::CommandConsole::setCommands(const QStringList& commands) {
    commands_ = commands;
    updateAutocomplete(text());
}

void UI::CommandConsole::submit() {
    const QString command = text();
    if (command.isEmpty()) {
        return;
    }
    emit sentCommandTriggered(command);
    clear();
}

void UI::CommandConsole::paintEvent(QPaintEvent* event) {
    QLineEdit::paintEvent(event);

    if (currentCommands_.isEmpty() || text().isEmpty()) {
        return;
    }

    const QString suffix = currentCommands_.mid(static_cast<int>(text().length()));
    if (suffix.isEmpty()) {
        return;
    }

    QPainter painter(this);
    painter.setPen(QColor(128, 128, 128));

    const QFontMetrics metrics(font());
    const QRect cursor = cursorRect();
    const int y = (height() + metrics.ascent() - metrics.descent()) / 2;
    const int textRight = width() - button_->width() - kButtonMargin;

    painter.save();
    painter.setClipRect(0, 0, textRight, height());
    painter.drawText(cursor.right() + 1, y, suffix);
    painter.restore();
}

void UI::CommandConsole::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
        case Qt::Key_Return:
        case Qt::Key_Enter:
            if (!text().isEmpty()) {
                history_.push_back(text());
                historyIndex_ = history_.size();
            }
            QLineEdit::keyPressEvent(event);
            return;

        case Qt::Key_Up:
            navigateHistory(-1);
            event->accept();
            return;

        case Qt::Key_Down:
            navigateHistory(+1);
            event->accept();
            return;

        default:
            break;
    }
    QLineEdit::keyPressEvent(event);
}

bool UI::CommandConsole::focusNextPrevChild(const bool next) {
    if (next && !currentCommands_.isEmpty()) {
        setText(currentCommands_);
        currentCommands_.clear();
        return true;
    }
    return QLineEdit::focusNextPrevChild(next);
}

void UI::CommandConsole::resizeEvent(QResizeEvent* event) {
    QLineEdit::resizeEvent(event);
    positionButton();
}

void UI::CommandConsole::changeEvent(QEvent* event) {
    if (event && event->type() == QEvent::LanguageChange) {
        translate();
    }
    QLineEdit::changeEvent(event);
}

void UI::CommandConsole::updateAutocomplete(const QString& text) {
    if (text.isEmpty()) {
        currentCommands_.clear();
        update();
        return;
    }
    for (const auto& cmd : commands_) {
        if (cmd.startsWith(text, Qt::CaseInsensitive)) {
            currentCommands_ = cmd;
            update();
            return;
        }
    }
    currentCommands_.clear();
    update();
}

void UI::CommandConsole::navigateHistory(const int delta) {
    if (history_.isEmpty()) {
        return;
    }

    const qsizetype n = history_.size();

    if (delta < 0) {                    // Up
        if (historyIndex_ <= 0) historyIndex_ = n - 1;
        else                    --historyIndex_;
        setText(history_[historyIndex_]);
    } else {                            // Down
        if (historyIndex_ >= n - 1) {
            historyIndex_ = n;
            clear();
        } else {
            ++historyIndex_;
            setText(history_[historyIndex_]);
        }
    }
}

void UI::CommandConsole::positionButton() const {
    if (!button_) {
        return;
    }
    const int x = width() - button_->width() - kButtonMargin;
    const int y = (height() - button_->height()) / 2;
    button_->move(x, y);
    button_->raise();
}

void UI::CommandConsole::translate() const {
    if (button_) {
        button_->setToolTip(tr("Enter command"));
    }
}