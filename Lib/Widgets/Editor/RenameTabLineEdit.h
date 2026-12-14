#ifndef OURPAINT_UI_EDITOR_RENAMETABLINEEDIT_H
#define OURPAINT_UI_EDITOR_RENAMETABLINEEDIT_H

#include <QLineEdit>

class QKeyEvent;
class QFocusEvent;

namespace UI {
    class RenameTabLineEdit final : public QLineEdit {
        Q_OBJECT

    public:
        explicit RenameTabLineEdit(QWidget *parent = nullptr);
        void setKeepOpenOnFocusOut(bool keepOpen);

    signals:
        void submitRequested(const QString& name);
        void cancelRequested();

    protected:
        void keyPressEvent(QKeyEvent *event) override;
        void focusInEvent(QFocusEvent *event) override;
        void focusOutEvent(QFocusEvent *event) override;

    private:
        void submitCurrentText();

        bool submittedForCurrentFocus_{false};
        bool keepOpenOnFocusOut_{false};
    };
}

#endif // OURPAINT_UI_EDITOR_RENAMETABLINEEDIT_H
