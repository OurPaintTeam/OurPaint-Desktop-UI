#include "SettingsStore.h"

#include <Controls/WidgetName.h>
#include <Diagnostics/ApplicationLogger.h>

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

#include <cmath>
#include <iterator>

namespace {
    using namespace UI;

    struct Setting {
        SettingsField field;
        const char *key;
    };

    constexpr Setting SETTINGS[]{
        {SettingsField::DefaultScriptsDirectory, "General/defaultScriptsDirectory"},
        {SettingsField::DefaultProjectsDirectory, "General/defaultProjectsDirectory"},
        {SettingsField::NotificationsEnabled, "General/notificationsEnabled"},
        {SettingsField::HideConstraintRendering, "General/hideConstraintRendering"},
        {SettingsField::Solver, "General/solver"},
        {SettingsField::Language, "General/language"},
        {SettingsField::Theme, "General/theme"},
        {SettingsField::GridEnabled, "Snap/gridEnabled"},
        {SettingsField::GridStep, "Snap/gridStep"},
        {SettingsField::SnapEnabled, "Snap/snapEnabled"},
        {SettingsField::SnapStep, "Snap/snapStep"},
        {SettingsField::AutomaticConstraintsEnabled, "Snap/automaticConstraintsEnabled"},
        {SettingsField::CoincidentEnabled, "Snap/coincidentEnabled"},
        {SettingsField::RaysEnabled, "Snap/raysEnabled"},
        {SettingsField::ParallelEnabled, "Snap/parallelEnabled"},
        {SettingsField::PerpendicularEnabled, "Snap/perpendicularEnabled"},
        {SettingsField::TangentEnabled, "Snap/tangentEnabled"},
        {SettingsField::ConcentricEnabled, "Snap/concentricEnabled"},
        {SettingsField::CollinearEnabled, "Snap/collinearEnabled"},
        {SettingsField::MidpointEnabled, "Snap/midpointEnabled"},
        {SettingsField::QuadrantsEnabled, "Snap/quadrantsEnabled"},
        {SettingsField::HorizontalEnabled, "Snap/horizontalEnabled"},
        {SettingsField::VerticalEnabled, "Snap/verticalEnabled"},
    };
    static_assert(std::size(SETTINGS) == static_cast<std::size_t>(SettingsField::VerticalEnabled) + 1);
    static_assert([] {
        for (std::size_t i = 0; i < std::size(SETTINGS); ++i) {
            if (static_cast<std::size_t>(SETTINGS[i].field) != i) {
                return false;
            }
        }
        return true;
    }());

    QString solverId(const SolverAlgorithm solver) {
        switch (solver) {
        case SolverAlgorithm::ML:
            return QStringLiteral("ml");
        case SolverAlgorithm::LM:
            return QStringLiteral("lm");
        case SolverAlgorithm::DogLeg:
            return QStringLiteral("dogleg");
        case SolverAlgorithm::Newton:
            return QStringLiteral("newton");
        case SolverAlgorithm::NewtonGauss:
            return QStringLiteral("newton_gauss");
        }
        return {};
    }

    bool solverFromValue(const QVariant& value, SolverAlgorithm& solver) {
        const QString text = value.toString().trimmed();
        bool isLegacyNumber = false;
        const int legacyIndex = text.toInt(&isLegacyNumber);
        if (isLegacyNumber) {
            if (legacyIndex < static_cast<int>(SolverAlgorithm::ML) ||
                legacyIndex > static_cast<int>(SolverAlgorithm::NewtonGauss)) {
                return false;
            }
            solver = static_cast<SolverAlgorithm>(legacyIndex);
            return true;
        }

        if (text.compare(QStringLiteral("ml"), Qt::CaseInsensitive) == 0) {
            solver = SolverAlgorithm::ML;
        } else if (text.compare(QStringLiteral("lm"), Qt::CaseInsensitive) == 0) {
            solver = SolverAlgorithm::LM;
        } else if (text.compare(QStringLiteral("dogleg"), Qt::CaseInsensitive) == 0) {
            solver = SolverAlgorithm::DogLeg;
        } else if (text.compare(QStringLiteral("newton"), Qt::CaseInsensitive) == 0) {
            solver = SolverAlgorithm::Newton;
        } else if (text.compare(QStringLiteral("newton_gauss"), Qt::CaseInsensitive) == 0) {
            solver = SolverAlgorithm::NewtonGauss;
        } else {
            return false;
        }
        return true;
    }

    bool applyValue(SettingsData& settings, const SettingsField field, const QVariant& value) {
        bool ok = false;
        switch (field) {
        case SettingsField::DefaultScriptsDirectory:
        case SettingsField::DefaultProjectsDirectory: {
            const QString path = value.toString().trimmed();
            if (path.isEmpty() || path.contains(QChar::Null) || !QDir::isAbsolutePath(path) ||
                !QFileInfo(path).isDir()) {
                return false;
            }
            const QString normalizedPath = QDir::cleanPath(path);
            if (field == SettingsField::DefaultScriptsDirectory) {
                settings.setDefaultScriptsDirectory(normalizedPath);
            } else {
                settings.setDefaultProjectsDirectory(normalizedPath);
            }
            return true;
        }
        case SettingsField::GridStep:
        case SettingsField::SnapStep: {
            const double step = value.toDouble(&ok);
            if (!ok || !std::isfinite(step) || step < SettingsData::MINIMUM_STEP ||
                step > SettingsData::MAXIMUM_STEP) {
                return false;
            }
            const double rounded = static_cast<double>(qRound(step));
            if (field == SettingsField::GridStep) {
                settings.setGridStep(rounded);
            } else {
                settings.setSnapStep(rounded);
            }
            return true;
        }
        case SettingsField::Solver: {
            SolverAlgorithm solver;
            if (!solverFromValue(value, solver)) {
                return false;
            }
            settings.setSolver(solver);
            return settings.value(field).toInt() == static_cast<int>(solver);
        }
        case SettingsField::Language:
        case SettingsField::Theme: {
            const int index = value.toString().toInt(&ok);
            if (!ok) {
                return false;
            }
            if (field == SettingsField::Language) {
                if (index < static_cast<int>(UiLanguage::English) ||
                    index > static_cast<int>(UiLanguage::Belarusian)) {
                    return false;
                }
                settings.setLanguage(static_cast<UiLanguage>(index));
            } else {
                if (index < static_cast<int>(ThemeVariant::Main) ||
                    index > static_cast<int>(ThemeVariant::Light)) {
                    return false;
                }
                settings.setTheme(static_cast<ThemeVariant>(index));
            }
            return settings.value(field).toInt() == index;
        }
        default: {
            const QString text = value.toString().toLower();
            if (text == QStringLiteral("true") || text == QStringLiteral("1")) {
                return settings.setFlag(field, true);
            }
            if (text == QStringLiteral("false") || text == QStringLiteral("0")) {
                return settings.setFlag(field, false);
            }
            return false;
        }
        }
    }
}

AppUI::SettingsStore::SettingsStore()
    : storage_(QSettings::IniFormat, QSettings::UserScope,
               QStringLiteral("OurPaint"), QStringLiteral("OurPaint")) {
    UI::assignObjectName(storage_, QStringLiteral("app.settings"));
    storage_.setFallbacksEnabled(false);
}

AppUI::SettingsStore::~SettingsStore() {
    sync();
}

UI::SettingsData AppUI::SettingsStore::defaults(const UI::UiLanguage language) {
    UI::SettingsData settings;
    QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (documentsPath.isEmpty()) {
        documentsPath = QDir::homePath();
    }

    settings.setDefaultProjectsDirectory(documentsPath);
    const QString scriptsDirectory = QDir(documentsPath).filePath(QStringLiteral("OurPaint/Scripts"));
    settings.setDefaultScriptsDirectory(QDir(scriptsDirectory).exists() ? scriptsDirectory : documentsPath);
    settings.setNotificationsEnabled(true);
    settings.setHideConstraintRendering(false);
    settings.setSolver(UI::SolverAlgorithm::LM);
    settings.setLanguage(language);
    settings.setTheme(UI::ThemeVariant::Main);
    settings.setGridEnabled(true);
    settings.setGridStep(1.0);
    settings.setSnapEnabled(true);
    settings.setSnapStep(1.0);
    settings.setAutomaticConstraintsEnabled(true);
    settings.setCoincidentEnabled(true);
    settings.setRaysEnabled(true);
    settings.setParallelEnabled(true);
    settings.setPerpendicularEnabled(true);
    settings.setTangentEnabled(true);
    settings.setConcentricEnabled(true);
    settings.setCollinearEnabled(true);
    settings.setMidpointEnabled(true);
    settings.setQuadrantsEnabled(true);
    settings.setHorizontalEnabled(true);
    settings.setVerticalEnabled(true);
    return settings;
}

UI::SettingsData AppUI::SettingsStore::load(const UI::UiLanguage language) const {
    auto settings = defaults(language);
    for (const auto& entry : SETTINGS) {
        const auto key = QString::fromLatin1(entry.key);
        if (storage_.contains(key) && !applyValue(settings, entry.field, storage_.value(key))) {
            UI::ApplicationLogger::write(UI::LogLevel::Warning, UI::LogCategory::Settings, &storage_,
                                         QStringLiteral("Invalid setting: %1").arg(key));
        }
    }
    return settings;
}

bool AppUI::SettingsStore::apply(UI::SettingsData& settings, const UI::SettingsCategory category,
                                 const UI::SettingsField field, const QVariant& value) const {
    const auto index = static_cast<std::size_t>(field);
    return index < std::size(SETTINGS) && SETTINGS[index].field == field &&
           UI::SettingsData::categoryFor(field) == category &&
           value.metaType() == settings.value(field).metaType() && applyValue(settings, field, value);
}

void AppUI::SettingsStore::save(const UI::SettingsData& settings, const UI::SettingsField field) {
    const auto index = static_cast<std::size_t>(field);
    if (index >= std::size(SETTINGS) || SETTINGS[index].field != field) {
        return;
    }
    const QVariant value = field == UI::SettingsField::Solver
                               ? QVariant(solverId(settings.solver()))
                               : settings.value(field);
    if (field == UI::SettingsField::Solver && value.toString().isEmpty()) {
        return;
    }
    storage_.setValue(QString::fromLatin1(SETTINGS[index].key), value);
}

bool AppUI::SettingsStore::dontAskAgainForProjectAssociation() const {
    return storage_.value(QStringLiteral("Application/dontAskAgainForProjectAssociation"), false).toBool();
}

bool AppUI::SettingsStore::setDontAskAgainForProjectAssociation(const bool dontAskAgain) {
    storage_.setValue(QStringLiteral("Application/dontAskAgainForProjectAssociation"), dontAskAgain);
    return sync();
}

bool AppUI::SettingsStore::sync() {
    storage_.sync();
    if (storage_.status() == QSettings::NoError) {
        return true;
    }
    UI::ApplicationLogger::write(UI::LogLevel::Warning, UI::LogCategory::Settings, &storage_,
                                 QStringLiteral("Could not synchronize application settings."));
    return false;
}
