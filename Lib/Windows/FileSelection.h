#pragma once
#include <QObject>
#include <functional>
#ifdef OURPAINT_WASM
#include <QTemporaryDir>
#endif
#include "../Actions/ActionTypes.h"

class QWidget;

namespace UI::Detail {
class FileSelection final : public QObject {
public:
    void setDirectories(const QString &projects, const QString &scripts);
    void choose(QWidget *owner, ActionId id, std::function<void(const QString &)> selected);
    QString droppedProject(const QString &path);

private:
    QString projectsDirectory_;
    QString scriptsDirectory_;
#ifdef OURPAINT_WASM
    QString createTemporaryFileCopy(const QString &fileName, const QByteArray &contents);
    QTemporaryDir importedFilesDirectory_;
#endif
};
}  // namespace UI::Detail
