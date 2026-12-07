#ifndef OURPAINT_SETTINGSTYPES_H
#define OURPAINT_SETTINGSTYPES_H
#include <QMetaType>

namespace UI {
    enum class SolverType {
        ML,
        LM,
        DOGLEG,
        NG,
    };


    enum class LanguageType {
        English,
        Russian,
        Belarusian,
    };


    enum class SettingsField {
        GeneralLanguage,
        GeneralNotificationsEnabled,
        GeneralSolver,

        SnapGridEnabled,
        SnapGridStep,
        SnapEnabled,
        SnapStep,
        SnapAutoConstraintsEnabled,
        SnapCoincidentEnabled,
        SnapParallelEnabled,
        SnapPerpendicularEnabled,
        SnapTangentEnabled,
        SnapHorizontalEnabled,
        SnapVerticalEnabled,
        SnapRaysEnabled,

        Count
    };


    struct GeneralSettings {
        LanguageType language{LanguageType::English};
        bool notificationsEnabled{true};
        SolverType solver{SolverType::ML};
    };


    struct SnapSettings {
        bool gridEnabled{true};
        double gridStep{1.0};

        bool snapEnabled{true};
        double snapStep{1.0};

        bool autoConstraintsEnabled{true};

        bool coincidentEnabled{true};
        bool parallelEnabled{true};
        bool perpendicularEnabled{true};
        bool tangentEnabled{true};
        bool horizontalEnabled{true};
        bool verticalEnabled{true};
        bool raysEnabled{true};
    };


    struct Settings {
        GeneralSettings general;
        SnapSettings snap;
    };
}

Q_DECLARE_METATYPE(UI::Settings)


Q_DECLARE_METATYPE(UI::SettingsField);
#endif //OURPAINT_SETTINGSTYPES_H
