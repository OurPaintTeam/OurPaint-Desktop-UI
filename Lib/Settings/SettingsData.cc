#include "SettingsData.h"

QString UI::SettingsData::defaultScriptsDirectory() const { return defaultScriptsDirectory_; }

void UI::SettingsData::setDefaultScriptsDirectory(const QString& path) { defaultScriptsDirectory_ = path; }

QString UI::SettingsData::defaultProjectsDirectory() const { return defaultProjectsDirectory_; }

void UI::SettingsData::setDefaultProjectsDirectory(const QString& path) { defaultProjectsDirectory_ = path; }

bool UI::SettingsData::notificationsEnabled() const { return notificationsEnabled_; }

void UI::SettingsData::setNotificationsEnabled(const bool enabled) { notificationsEnabled_ = enabled; }

bool UI::SettingsData::hideConstraintRendering() const { return hideConstraintRendering_; }

void UI::SettingsData::setHideConstraintRendering(const bool hidden) { hideConstraintRendering_ = hidden; }

UI::SolverAlgorithm UI::SettingsData::solver() const { return solver_; }

void UI::SettingsData::setSolver(const SolverAlgorithm solver) { solver_ = solver; }

UI::UiLanguage UI::SettingsData::language() const { return language_; }

void UI::SettingsData::setLanguage(const UiLanguage language) { language_ = language; }

UI::ThemeVariant UI::SettingsData::theme() const { return theme_; }

void UI::SettingsData::setTheme(const ThemeVariant theme) { theme_ = theme; }

bool UI::SettingsData::gridEnabled() const { return gridEnabled_; }

void UI::SettingsData::setGridEnabled(const bool enabled) { gridEnabled_ = enabled; }

double UI::SettingsData::gridStep() const { return gridStep_; }

void UI::SettingsData::setGridStep(const double step) { gridStep_ = step; }

bool UI::SettingsData::snapEnabled() const { return snapEnabled_; }

void UI::SettingsData::setSnapEnabled(const bool enabled) { snapEnabled_ = enabled; }

double UI::SettingsData::snapStep() const { return snapStep_; }

void UI::SettingsData::setSnapStep(const double step) { snapStep_ = step; }

bool UI::SettingsData::automaticConstraintsEnabled() const { return automaticConstraintsEnabled_; }

void UI::SettingsData::setAutomaticConstraintsEnabled(const bool enabled) { automaticConstraintsEnabled_ = enabled; }

bool UI::SettingsData::setFlag(const SettingsField field, const bool value) {
    switch (field) {
        case SettingsField::NotificationsEnabled:
            setNotificationsEnabled(value);
            break;
        case SettingsField::HideConstraintRendering:
            setHideConstraintRendering(value);
            break;
        case SettingsField::GridEnabled:
            setGridEnabled(value);
            break;
        case SettingsField::SnapEnabled:
            setSnapEnabled(value);
            break;
        case SettingsField::AutomaticConstraintsEnabled:
            setAutomaticConstraintsEnabled(value);
            break;
        default:
            return false;
    }
    return true;
}

QVariant UI::SettingsData::value(const SettingsField field) const {
    switch (field) {
        case SettingsField::DefaultScriptsDirectory:
            return defaultScriptsDirectory_;
        case SettingsField::DefaultProjectsDirectory:
            return defaultProjectsDirectory_;
        case SettingsField::NotificationsEnabled:
            return notificationsEnabled_;
        case SettingsField::HideConstraintRendering:
            return hideConstraintRendering_;
        case SettingsField::Solver:
            return static_cast<int>(solver_);
        case SettingsField::Language:
            return static_cast<int>(language_);
        case SettingsField::Theme:
            return static_cast<int>(theme_);
        case SettingsField::GridEnabled:
            return gridEnabled_;
        case SettingsField::GridStep:
            return gridStep_;
        case SettingsField::SnapEnabled:
            return snapEnabled_;
        case SettingsField::SnapStep:
            return snapStep_;
        case SettingsField::AutomaticConstraintsEnabled:
            return automaticConstraintsEnabled_;
    }
    return {};
}
