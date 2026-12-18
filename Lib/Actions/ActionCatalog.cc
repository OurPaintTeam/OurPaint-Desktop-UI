#include "ActionCatalog.h"

#include "../Controls/SketchToolTypes.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>

namespace {
    struct ConstraintShortcutDefinition {
        UI::ConstraintType constraint;
        Qt::KeyboardModifier modifier;
        Qt::Key key;
    };

    constexpr std::array CONSTRAINT_SHORTCUTS{
        ConstraintShortcutDefinition{UI::ConstraintType::Distance, Qt::NoModifier, Qt::Key_0},
        ConstraintShortcutDefinition{UI::ConstraintType::HorizontalDistance, Qt::NoModifier, Qt::Key_1},
        ConstraintShortcutDefinition{UI::ConstraintType::VerticalDistance, Qt::NoModifier, Qt::Key_2},
        ConstraintShortcutDefinition{UI::ConstraintType::Radius, Qt::NoModifier, Qt::Key_3},
        ConstraintShortcutDefinition{UI::ConstraintType::Diameter, Qt::NoModifier, Qt::Key_4},
        ConstraintShortcutDefinition{UI::ConstraintType::Angle, Qt::NoModifier, Qt::Key_5},
        ConstraintShortcutDefinition{UI::ConstraintType::Coincident, Qt::NoModifier, Qt::Key_6},
        ConstraintShortcutDefinition{UI::ConstraintType::Horizontal, Qt::NoModifier, Qt::Key_7},
        ConstraintShortcutDefinition{UI::ConstraintType::Vertical, Qt::NoModifier, Qt::Key_8},
        ConstraintShortcutDefinition{UI::ConstraintType::Parallel, Qt::NoModifier, Qt::Key_9},
        ConstraintShortcutDefinition{UI::ConstraintType::Perpendicular, Qt::ShiftModifier, Qt::Key_0},
        ConstraintShortcutDefinition{UI::ConstraintType::Tangent, Qt::ShiftModifier, Qt::Key_1},
        ConstraintShortcutDefinition{UI::ConstraintType::Equal, Qt::ShiftModifier, Qt::Key_2},
        ConstraintShortcutDefinition{UI::ConstraintType::Fixed, Qt::ShiftModifier, Qt::Key_3},
        ConstraintShortcutDefinition{UI::ConstraintType::Concentric, Qt::ShiftModifier, Qt::Key_4},
        ConstraintShortcutDefinition{UI::ConstraintType::Collinear, Qt::ShiftModifier, Qt::Key_5},
        ConstraintShortcutDefinition{UI::ConstraintType::Midpoint, Qt::ShiftModifier, Qt::Key_6},
        ConstraintShortcutDefinition{UI::ConstraintType::Symmetric, Qt::ShiftModifier, Qt::Key_7},
        ConstraintShortcutDefinition{UI::ConstraintType::CurvatureG1, Qt::ShiftModifier, Qt::Key_8},
        ConstraintShortcutDefinition{UI::ConstraintType::CurvatureG2, Qt::ShiftModifier, Qt::Key_9},
        ConstraintShortcutDefinition{UI::ConstraintType::CurvatureG3, Qt::ControlModifier, Qt::Key_0}
    };

    static_assert(CONSTRAINT_SHORTCUTS.size() == UI::USER_CONSTRAINT_ORDER.size());
    static_assert([] {
        for (std::size_t index = 0; index < CONSTRAINT_SHORTCUTS.size(); ++index) {
            bool constraintIsListed = false;
            for (const UI::ConstraintType constraint : UI::USER_CONSTRAINT_ORDER) {
                constraintIsListed = constraintIsListed ||
                                     CONSTRAINT_SHORTCUTS[index].constraint == constraint;
            }
            if (!constraintIsListed) {
                return false;
            }
            for (std::size_t otherIndex = index + 1; otherIndex < CONSTRAINT_SHORTCUTS.size(); ++otherIndex) {
                if (CONSTRAINT_SHORTCUTS[index].constraint == CONSTRAINT_SHORTCUTS[otherIndex].constraint ||
                    (CONSTRAINT_SHORTCUTS[index].modifier == CONSTRAINT_SHORTCUTS[otherIndex].modifier &&
                     CONSTRAINT_SHORTCUTS[index].key == CONSTRAINT_SHORTCUTS[otherIndex].key)) {
                    return false;
                }
            }
        }
        return true;
    }());
}

std::span<const UI::ActionDefinition> UI::actionDefinitions() {
    static constexpr ActionDefinition DEFINITIONS[]{
        {ActionId::OpenDocumentFile, "ui.action.document.open", TextId::FileOpen,
#ifdef OURPAINT_WASM
         std::nullopt, QKeySequence::Open},
#else
         ButtonName::OpenDirectory, QKeySequence::Open},
#endif
        {ActionId::OpenScriptFile, "ui.action.script.open", TextId::FileScript, std::nullopt},
        {ActionId::OpenFileMenu, "ui.action.menu.file.open", TextId::EditorFileTooltip,
         ButtonName::EditorFile, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::OpenAboutMenu, "ui.action.menu.about.open", TextId::ApplicationName,
         ButtonName::EditorLogo, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::CreateDocument, "ui.action.document.create", TextId::FileCreate,
#ifdef OURPAINT_WASM
         std::nullopt, QKeySequence::New},
#else
         ButtonName::CreateDocument, QKeySequence::New},
#endif
        {ActionId::OpenExportMenu, "ui.action.document.export", TextId::FileExport, std::nullopt},
        {ActionId::ShowAboutApplication, "ui.action.application.about", TextId::AboutApplication,
         std::nullopt},
        {ActionId::ExportPng, "ui.action.document.export.png", TextId::ExportPng,
         std::nullopt, QKeySequence::UnknownKey, nullptr, ActionStyleRole::Default, true},
        {ActionId::ExportJpg, "ui.action.document.export.jpg", TextId::ExportJpg,
         std::nullopt, QKeySequence::UnknownKey, nullptr, ActionStyleRole::Default, true},
        {ActionId::ExportPdf, "ui.action.document.export.pdf", TextId::ExportPdf,
         std::nullopt, QKeySequence::UnknownKey, nullptr, ActionStyleRole::Default, true},
        {ActionId::ExportSvg, "ui.action.document.export.svg", TextId::ExportSvg,
         std::nullopt, QKeySequence::UnknownKey, nullptr, ActionStyleRole::Default, true},
        {ActionId::ExportOurPaint, "ui.action.document.export.ourp", TextId::ExportOurPaint,
         std::nullopt, QKeySequence::UnknownKey, nullptr, ActionStyleRole::Default, true},
#ifdef OURPAINT_WASM
        {ActionId::DownloadDocument, "ui.action.document.download", TextId::FileDownload,
         std::nullopt, QKeySequence::Save},
        {ActionId::DownloadAllDocuments, "ui.action.document.downloadAll", TextId::FileDownloadAll,
         std::nullopt, QKeySequence::UnknownKey, "Ctrl+Shift+S"},
#else
        {ActionId::SaveDocument, "ui.action.document.save", TextId::FileSave,
         std::nullopt, QKeySequence::Save},
        {ActionId::SaveAllDocuments, "ui.action.document.saveAll", TextId::FileSaveAll,
         std::nullopt, QKeySequence::UnknownKey, "Ctrl+Shift+S"},
#endif
        {ActionId::Undo, "ui.action.editor.undo", TextId::EditorUndoTooltip,
         ButtonName::EditorUndo, QKeySequence::Undo, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::Redo, "ui.action.editor.redo", TextId::EditorRedoTooltip,
         ButtonName::EditorRedo, QKeySequence::Redo, "Ctrl+Shift+Z", ActionStyleRole::CompactTopBar},
        {ActionId::ToggleDocumentTabs, "ui.action.panel.documentTabs", TextId::EditorDocumentTabsTooltip,
         ButtonName::EditorDocumentTabs, QKeySequence::UnknownKey, nullptr,
         ActionStyleRole::CompactTopBar},
        {ActionId::ToggleConsole, "ui.action.panel.console", TextId::EditorConsoleTooltip,
         ButtonName::EditorConsole, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::ToggleConstructionTree, "ui.action.panel.constructionTree",
         TextId::EditorConstructionTreeTooltip, ButtonName::EditorConstructionTree,
         QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::ToggleSettings, "ui.action.panel.settings", TextId::EditorSettingsTooltip,
         ButtonName::EditorSettings, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
#ifndef OURPAINT_WASM
        {ActionId::SelectDocument, "ui.action.document.select", std::nullopt, std::nullopt},
#endif
        {ActionId::RenameDocument, "ui.action.document.rename", std::nullopt, std::nullopt},
        {ActionId::CloseDocument, "ui.action.document.close", std::nullopt, std::nullopt},
#ifndef OURPAINT_WASM
        {ActionId::DeleteDocument, "ui.action.document.delete", std::nullopt, std::nullopt},
        {ActionId::DetachDocument, "ui.action.document.detach", std::nullopt, std::nullopt},
        {ActionId::ReturnDocumentToMain, "ui.action.document.returnToMain", TextId::ReturnToMainTooltip,
         ButtonName::LightEditorHome},
#endif
        {ActionId::ActivateSketchAction, "ui.action.sketch.activate", std::nullopt, std::nullopt},
        {ActionId::UpdateSettings, "ui.action.settings.update", std::nullopt, std::nullopt}
    };
    static_assert(std::size(DEFINITIONS) == static_cast<std::size_t>(ActionId::UpdateSettings) + 1);
    static_assert([] {
        for (std::size_t index = 0; index < std::size(DEFINITIONS); ++index) {
            if (static_cast<std::size_t>(DEFINITIONS[index].id) != index) {
                return false;
            }
        }
        return true;
    }());
    return DEFINITIONS;
}

const UI::ActionDefinition& UI::actionDefinition(const ActionId id) {
    const auto index = static_cast<std::size_t>(id);
    const auto definitions = actionDefinitions();
    if (index >= definitions.size()) {
        qFatal("Unknown action id");
    }
    return definitions[index];
}

bool UI::isExportAction(const ActionId id) {
    for (const auto& entry : actionDefinitions()) {
        if (entry.id == id) {
            return entry.exportAction;
        }
    }
    return false;
}

QString UI::actionObjectName(const ActionId id) {
    return QString::fromLatin1(actionDefinition(id).objectName);
}

QString UI::actionObjectName(const SketchAction& action) {
    return std::visit([](const auto value) {
        return objectNameFor(value);
    }, action);
}

QKeySequence UI::constraintShortcut(const ConstraintType constraint) {
    for (const auto& definition : CONSTRAINT_SHORTCUTS) {
        if (definition.constraint == constraint) {
            return QKeySequence(QKeyCombination(definition.modifier, definition.key));
        }
    }
    return {};
}

QString UI::constraintShortcutLabel(const ConstraintType constraint) {
    const QString shortcut = constraintShortcut(constraint).toString();
    QString readableShortcut = shortcut;
    readableShortcut.replace(QLatin1Char('+'), QStringLiteral(" + "));
    return readableShortcut;
}
