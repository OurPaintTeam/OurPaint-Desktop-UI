#ifndef OURPAINT_APP_PROJECTFILEASSOCIATIONMANAGER_H
#define OURPAINT_APP_PROJECTFILEASSOCIATIONMANAGER_H

#include <Settings/SettingsStore.h>

#include <QObject>
#include <QPointer>

namespace UI {
    class FileAssociationPanel;
}

namespace AppUI {
    class ProjectFileAssociationManager final : public QObject {
    public:
        enum class PromptMode {
            IfNeeded,
            Always
        };

        explicit ProjectFileAssociationManager(QObject *parent = nullptr);
        void start(PromptMode promptMode = PromptMode::IfNeeded);

    private:
        void presentPrompt();

        SettingsStore settingsStore_;
        QPointer<UI::FileAssociationPanel> prompt_;
    };
}

#endif // OURPAINT_APP_PROJECTFILEASSOCIATIONMANAGER_H
