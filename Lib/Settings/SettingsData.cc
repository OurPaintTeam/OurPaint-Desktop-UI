#include "SettingsData.h"

#ifndef OURPAINT_WASM
QString UI::SettingsData::defaultScriptsDirectory() const {
    return defaultScriptsDirectory_;
}

void UI::SettingsData::setDefaultScriptsDirectory(const QString& path) {
    defaultScriptsDirectory_ = path;
}

QString UI::SettingsData::defaultProjectsDirectory() const {
    return defaultProjectsDirectory_;
}

void UI::SettingsData::setDefaultProjectsDirectory(const QString& path) {
    defaultProjectsDirectory_ = path;
}

#endif
bool UI::SettingsData::notificationsEnabled() const {
    return notificationsEnabled_;
}

void UI::SettingsData::setNotificationsEnabled(const bool enabled) {
    notificationsEnabled_ = enabled;
}

bool UI::SettingsData::hideConstraintRendering() const {
    return hideConstraintRendering_;
}

void UI::SettingsData::setHideConstraintRendering(const bool hidden) {
    hideConstraintRendering_ = hidden;
}

UI::SolverAlgorithm UI::SettingsData::solver() const {
    return solver_;
}

void UI::SettingsData::setSolver(const SolverAlgorithm solver) {
    solver_ = solver;
}

UI::UiLanguage UI::SettingsData::language() const {
    return language_;
}

void UI::SettingsData::setLanguage(const UiLanguage language) {
    language_ = language;
}

UI::ThemeVariant UI::SettingsData::theme() const {
    return theme_;
}

void UI::SettingsData::setTheme(const ThemeVariant theme) {
    theme_ = theme;
}

bool UI::SettingsData::gridEnabled() const {
    return gridEnabled_;
}

void UI::SettingsData::setGridEnabled(const bool enabled) {
    gridEnabled_ = enabled;
}

double UI::SettingsData::gridStep() const {
    return gridStep_;
}

void UI::SettingsData::setGridStep(const double step) {
    gridStep_ = step;
}

bool UI::SettingsData::snapEnabled() const {
    return snapEnabled_;
}

void UI::SettingsData::setSnapEnabled(const bool enabled) {
    snapEnabled_ = enabled;
}

double UI::SettingsData::snapStep() const {
    return snapStep_;
}

void UI::SettingsData::setSnapStep(const double step) {
    snapStep_ = step;
}

bool UI::SettingsData::automaticConstraintsEnabled() const {
    return automaticConstraintsEnabled_;
}

void UI::SettingsData::setAutomaticConstraintsEnabled(const bool enabled) {
    automaticConstraintsEnabled_ = enabled;
}

bool UI::SettingsData::coincidentEnabled() const {
    return coincidentEnabled_;
}

void UI::SettingsData::setCoincidentEnabled(const bool enabled) {
    coincidentEnabled_ = enabled;
}

bool UI::SettingsData::raysEnabled() const {
    return raysEnabled_;
}

void UI::SettingsData::setRaysEnabled(const bool enabled) {
    raysEnabled_ = enabled;
}

bool UI::SettingsData::parallelEnabled() const {
    return parallelEnabled_;
}

void UI::SettingsData::setParallelEnabled(const bool enabled) {
    parallelEnabled_ = enabled;
}

bool UI::SettingsData::perpendicularEnabled() const {
    return perpendicularEnabled_;
}

void UI::SettingsData::setPerpendicularEnabled(const bool enabled) {
    perpendicularEnabled_ = enabled;
}

bool UI::SettingsData::tangentEnabled() const {
    return tangentEnabled_;
}

void UI::SettingsData::setTangentEnabled(const bool enabled) {
    tangentEnabled_ = enabled;
}

bool UI::SettingsData::concentricEnabled() const {
    return concentricEnabled_;
}

void UI::SettingsData::setConcentricEnabled(const bool enabled) {
    concentricEnabled_ = enabled;
}

bool UI::SettingsData::collinearEnabled() const {
    return collinearEnabled_;
}

void UI::SettingsData::setCollinearEnabled(const bool enabled) {
    collinearEnabled_ = enabled;
}

bool UI::SettingsData::midpointEnabled() const {
    return midpointEnabled_;
}

void UI::SettingsData::setMidpointEnabled(const bool enabled) {
    midpointEnabled_ = enabled;
}

bool UI::SettingsData::quadrantsEnabled() const {
    return quadrantsEnabled_;
}

void UI::SettingsData::setQuadrantsEnabled(const bool enabled) {
    quadrantsEnabled_ = enabled;
}

bool UI::SettingsData::horizontalEnabled() const {
    return horizontalEnabled_;
}

void UI::SettingsData::setHorizontalEnabled(const bool enabled) {
    horizontalEnabled_ = enabled;
}

bool UI::SettingsData::verticalEnabled() const {
    return verticalEnabled_;
}

void UI::SettingsData::setVerticalEnabled(const bool enabled) {
    verticalEnabled_ = enabled;
}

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
    case SettingsField::CoincidentEnabled:
        setCoincidentEnabled(value);
        break;
    case SettingsField::RaysEnabled:
        setRaysEnabled(value);
        break;
    case SettingsField::ParallelEnabled:
        setParallelEnabled(value);
        break;
    case SettingsField::PerpendicularEnabled:
        setPerpendicularEnabled(value);
        break;
    case SettingsField::TangentEnabled:
        setTangentEnabled(value);
        break;
    case SettingsField::ConcentricEnabled:
        setConcentricEnabled(value);
        break;
    case SettingsField::CollinearEnabled:
        setCollinearEnabled(value);
        break;
    case SettingsField::MidpointEnabled:
        setMidpointEnabled(value);
        break;
    case SettingsField::QuadrantsEnabled:
        setQuadrantsEnabled(value);
        break;
    case SettingsField::HorizontalEnabled:
        setHorizontalEnabled(value);
        break;
    case SettingsField::VerticalEnabled:
        setVerticalEnabled(value);
        break;
    default:
        return false;
    }
    return true;
}

QVariant UI::SettingsData::value(const SettingsField field) const {
    switch (field) {
#ifndef OURPAINT_WASM
    case SettingsField::DefaultScriptsDirectory:
        return defaultScriptsDirectory_;
    case SettingsField::DefaultProjectsDirectory:
        return defaultProjectsDirectory_;
#endif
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
    case SettingsField::CoincidentEnabled:
        return coincidentEnabled_;
    case SettingsField::RaysEnabled:
        return raysEnabled_;
    case SettingsField::ParallelEnabled:
        return parallelEnabled_;
    case SettingsField::PerpendicularEnabled:
        return perpendicularEnabled_;
    case SettingsField::TangentEnabled:
        return tangentEnabled_;
    case SettingsField::ConcentricEnabled:
        return concentricEnabled_;
    case SettingsField::CollinearEnabled:
        return collinearEnabled_;
    case SettingsField::MidpointEnabled:
        return midpointEnabled_;
    case SettingsField::QuadrantsEnabled:
        return quadrantsEnabled_;
    case SettingsField::HorizontalEnabled:
        return horizontalEnabled_;
    case SettingsField::VerticalEnabled:
        return verticalEnabled_;
    }
    return {};
}

