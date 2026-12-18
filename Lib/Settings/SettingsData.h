#ifndef OURPAINT_UI_SETTINGS_SETTINGSDATA_H
#define OURPAINT_UI_SETTINGS_SETTINGSDATA_H

#include "../Appearance/AppTheme.h"
#include "../Localization/LocalizationTypes.h"

#include <QString>
#include <QVariant>

namespace UI {
    enum class SettingsCategory {
        General,
        Snap
    };

    enum class SettingsField {
        DefaultScriptsDirectory,
        DefaultProjectsDirectory,
        NotificationsEnabled,
        HideConstraintRendering,
        Solver,
        Language,
        Theme,
        GridEnabled,
        GridStep,
        SnapEnabled,
        SnapStep,
        AutomaticConstraintsEnabled,
    };

    enum class SolverAlgorithm {
        ML,
        LM,
        DogLeg,
        Newton,
        NewtonGauss
    };

    class SettingsData final {
    public:
        static constexpr double MINIMUM_STEP = 1.0;
        static constexpr double MAXIMUM_STEP = 20.0;
        bool operator==(const SettingsData&) const = default;

        QString defaultScriptsDirectory() const;
        void setDefaultScriptsDirectory(const QString& path);
        QString defaultProjectsDirectory() const;
        void setDefaultProjectsDirectory(const QString& path);
        bool notificationsEnabled() const;
        void setNotificationsEnabled(bool enabled);
        bool hideConstraintRendering() const;
        void setHideConstraintRendering(bool hidden);
        SolverAlgorithm solver() const;
        void setSolver(SolverAlgorithm solver);
        UiLanguage language() const;
        void setLanguage(UiLanguage language);
        ThemeVariant theme() const;
        void setTheme(ThemeVariant theme);

        bool gridEnabled() const;
        void setGridEnabled(bool enabled);
        double gridStep() const;
        void setGridStep(double step);
        bool snapEnabled() const;
        void setSnapEnabled(bool enabled);
        double snapStep() const;
        void setSnapStep(double step);
        bool automaticConstraintsEnabled() const;
        void setAutomaticConstraintsEnabled(bool enabled);

        QVariant value(SettingsField field) const;
        bool setFlag(SettingsField field, bool value);
        static constexpr SettingsCategory categoryFor(const SettingsField field) {
            return field <= SettingsField::Theme ? SettingsCategory::General : SettingsCategory::Snap;
        }

    private:
        QString defaultScriptsDirectory_;
        QString defaultProjectsDirectory_;
        bool notificationsEnabled_{};
        bool hideConstraintRendering_{};
        SolverAlgorithm solver_{};
        UiLanguage language_{};
        ThemeVariant theme_{};
        bool gridEnabled_{};
        double gridStep_{};
        bool snapEnabled_{};
        double snapStep_{};
        bool automaticConstraintsEnabled_{};
    };
}

#endif // OURPAINT_UI_SETTINGS_SETTINGSDATA_H
