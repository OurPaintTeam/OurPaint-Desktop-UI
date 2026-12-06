#ifndef OURPAINT_APP_CONTROLLER_H
#define OURPAINT_APP_CONTROLLER_H

#include <QObject>
#include <QStringList>
#include <QVector>
#include <QSet>
#include "../Lib/Core/DocumentTypes.h"

namespace UI { class UIManager; }
namespace AppUI {
class Controller final : public QObject {
    Q_OBJECT
public:
    explicit Controller(QObject* parent = nullptr);
    ~Controller() override;
    void openFilesFromCommandLine(const QStringList& paths);
    UI::UIManager* ui() const { return ui_; }
private:
    void connectApi();
    void loadDemoFiles();
    void showSaveQuestion();
    UI::UIManager* ui_{nullptr};
    QVector<UI::ProjectData> demoFiles_;
    QSet<QString> knownNames_;
    qint64 nextId_{1000};
};
}
#endif
