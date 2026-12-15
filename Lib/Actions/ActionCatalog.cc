#include "ActionCatalog.h"

#include "../Controls/SketchToolTypes.h"

#include <algorithm>
#include <iterator>

std::span<const UI::ActionDefinition> UI::actionDefinitions() {
    static constexpr ActionDefinition DEFINITIONS[]{
        {ActionId::OpenDocumentFile, "ui.action.document.open", TextId::FileOpen,
         ButtonName::OpenDirectory, QKeySequence::Open},
        {ActionId::OpenScriptFile, "ui.action.script.open", TextId::FileScript, std::nullopt},
        {ActionId::OpenFileMenu, "ui.action.menu.file.open", TextId::EditorFileTooltip,
         ButtonName::EditorFile, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::OpenAboutMenu, "ui.action.menu.about.open", TextId::ApplicationName,
         ButtonName::EditorLogo, QKeySequence::UnknownKey, nullptr, ActionStyleRole::CompactTopBar},
        {ActionId::CreateDocument, "ui.action.document.create", TextId::FileCreate,
         ButtonName::CreateDocument, QKeySequence::New},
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
        {ActionId::SaveDocument, "ui.action.document.save", TextId::FileSave,
         std::nullopt, QKeySequence::Save},
        {ActionId::SaveAllDocuments, "ui.action.document.saveAll", TextId::FileSaveAll,
         std::nullopt, QKeySequence::UnknownKey, "Ctrl+Shift+S"},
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
        {ActionId::SelectDocument, "ui.action.document.select", std::nullopt, std::nullopt},
        {ActionId::RenameDocument, "ui.action.document.rename", std::nullopt, std::nullopt},
        {ActionId::CloseDocument, "ui.action.document.close", std::nullopt, std::nullopt},
        {ActionId::DeleteDocument, "ui.action.document.delete", std::nullopt, std::nullopt},
        {ActionId::DetachDocument, "ui.action.document.detach", std::nullopt, std::nullopt},
        {ActionId::ReturnDocumentToMain, "ui.action.document.returnToMain", TextId::ReturnToMainTooltip,
         ButtonName::LightEditorHome},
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
    const auto position = std::find(USER_CONSTRAINT_ORDER.cbegin(), USER_CONSTRAINT_ORDER.cend(), constraint);
    if (position == USER_CONSTRAINT_ORDER.cend()) {
        return {};
    }
    const int index = static_cast<int>(position - USER_CONSTRAINT_ORDER.cbegin());
    constexpr int DIGIT_SHORTCUTS_PER_MODIFIER = 10;
    constexpr int FIRST_CONTROL_SHORTCUT_INDEX = DIGIT_SHORTCUTS_PER_MODIFIER * 2;
    const auto digit = static_cast<Qt::Key>(Qt::Key_0 + index % DIGIT_SHORTCUTS_PER_MODIFIER);
    if (index < DIGIT_SHORTCUTS_PER_MODIFIER) {
        return QKeySequence(QKeyCombination(digit));
    }
    if (index < FIRST_CONTROL_SHORTCUT_INDEX) {
        return QKeySequence(Qt::ShiftModifier | digit);
    }
    return QKeySequence(Qt::ControlModifier | digit);
}

QString UI::constraintShortcutLabel(const ConstraintType constraint) {
    const QString shortcut = constraintShortcut(constraint).toString();
    QString readableShortcut = shortcut;
    readableShortcut.replace(QLatin1Char('+'), QStringLiteral(" + "));
    return readableShortcut;
}
