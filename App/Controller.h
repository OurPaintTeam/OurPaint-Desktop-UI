#ifndef OURPAINT_APP_CONTROLLER_H
#define OURPAINT_APP_CONTROLLER_H

#include <QObject>
#include <QStringList>
#include <QVector>
#include <QSet>
#include <QMap>
#include "../Lib/Core/DocumentTypes.h"

namespace UI {
    class UIManager;
}

namespace AppUI {
    class Controller final : public QObject {
        Q_OBJECT

    public:
        explicit Controller(QObject *parent = nullptr);
        ~Controller() override;

        void initProjects();
        QString ensureUniqueName(const QString& requested) const;
        UI::DocumentId createProject(const QString& requestedName, bool asTab);
        UI::ProjectData projectData(UI::DocumentId id) const;
        void openFilesFromCommandLine(const QStringList& paths);
        UI::UIManager* ui() const { return ui_; }

    private:
        void connectApi();
        QVector<UI::ProjectData> allProjects() const;
        void loadSettings();
        void showSaveQuestion();

        UI::UIManager *ui_{nullptr};
        QMap<UI::DocumentId, UI::ProjectData> projects_;
        qint64 nextId_{1};
        int nextProjectNumber_{11};
    };
}
#endif
