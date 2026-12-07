#ifndef OURPAINT_DESKTOP_UI_COMMANDCONSOLE_H
#define OURPAINT_DESKTOP_UI_COMMANDCONSOLE_H

#include <QLineEdit>
#include <QStringList>
#include <QVector>

class QKeyEvent;
class QPaintEvent;
class QPushButton;
class QResizeEvent;

namespace UI {
    class CommandConsole final : public QLineEdit {
        Q_OBJECT
    public:
        explicit CommandConsole(QWidget* parent = nullptr);

        void setCommands(const QStringList& commands);
        QStringList commands() const { return commands_; }

        void submit();

        signals:
            void sentCommandTriggered(const QString& command);

    protected:
        void paintEvent(QPaintEvent* event) override;
        void keyPressEvent(QKeyEvent* event) override;
        bool focusNextPrevChild(bool next) override;
        void resizeEvent(QResizeEvent* event) override;
        void changeEvent(QEvent* event) override;

    private:
        void updateAutocomplete(const QString& text);
        void navigateHistory(int delta);
        void positionButton() const;
        void translate() const;

        QPushButton* button_{nullptr};

        QStringList      commands_;
        QString          currentCommands_;
        QVector<QString> history_;
        qsizetype        historyIndex_ = -1;
    };
}
#endif