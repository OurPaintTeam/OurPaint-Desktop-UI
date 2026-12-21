#ifndef OURPAINT_UI_MODALPANEL_H
#define OURPAINT_UI_MODALPANEL_H

#include <QStringList>
#include <QVector>

#include "BaseFramelessPanel.h"

class QKeyEvent;
class QPushButton;

namespace UI {
class ModalPanel : public BaseFramelessPanel {
    Q_OBJECT

public:
    void present();

protected:
    ModalPanel(TextId title, const QSize &size, QWidget *parent);
    QPushButton *addButtons(TextId acceptText, TextId cancelText);
    QVector<QPushButton *> addButtonRow(const QVector<TextId> &buttonTexts, const QStringList &objectNames);
    void keyPressEvent(QKeyEvent *event) override;
};
}  // namespace UI

#endif  // OURPAINT_UI_MODALPANEL_H
