#ifndef OURPAINT_APP_SETTINGSSTORE_H
#define OURPAINT_APP_SETTINGSSTORE_H

#include <Settings/SettingsData.h>

#include <QSettings>

namespace AppUI {
    class SettingsStore final {
    public:
        SettingsStore();
        ~SettingsStore();

        static UI::SettingsData defaults(UI::UiLanguage language = UI::UiLanguage::English);
        UI::SettingsData load(UI::UiLanguage language) const;
        bool apply(UI::SettingsData& settings, UI::SettingsCategory category,
                   UI::SettingsField field, const QVariant& value) const;
        void save(const UI::SettingsData& settings, UI::SettingsField field);
        bool dontAskAgainForProjectAssociation() const;
        bool setDontAskAgainForProjectAssociation(bool dontAskAgain);
        bool sync();

    private:
        QSettings storage_;
    };
}

#endif // OURPAINT_APP_SETTINGSSTORE_H
