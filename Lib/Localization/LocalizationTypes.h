#ifndef OURPAINT_UI_LOCALIZATIONTYPES_H
#define OURPAINT_UI_LOCALIZATIONTYPES_H

namespace UI {
    enum class TextId {
        ApplicationName,
        AboutApplicationTagline,
#ifndef OURPAINT_WASM
        LightEditorTitle,
#endif
        DocumentNamePlaceholder,
#ifndef OURPAINT_WASM
        ProjectSearchPlaceholder,
        RecentProjects,
#endif
        InvalidDocumentName,

#ifndef OURPAINT_WASM
        OpenDirectoryTooltip,
#endif
#ifndef OURPAINT_WASM
        OpenProjectTitle,
#endif
        ProjectFileFilter,
#ifndef OURPAINT_WASM
        OpenScriptTitle,
#endif
        ScriptFileFilter,
#ifndef OURPAINT_WASM
        DeleteDocumentTooltip,
        EditDocumentTooltip,
        DeleteDocumentConfirmationTitle,
        DeleteDocumentConfirmationPrompt,
        SaveDocumentConfirmationTitle,
        SaveDocumentConfirmationPrompt,
        UnsavedChangesTitle,
        UnsavedChangesPrompt,
        DiscardChanges,
        DocumentSaveFailed,
        SaveDocumentPathLabel,
        InvalidSaveDocumentPath,
#endif
        ParameterTitle,
        ParameterApply,
        ParameterCancel,
        ConstraintShortcut,
        OverflowButtonsTooltip,
        ConfirmYes,
        ConfirmNo,
#ifndef OURPAINT_WASM
        EmptyDocumentList,
        NoMatchingProjects,
#endif
#ifndef OURPAINT_WASM
        MinimizeTooltip,
        MaximizeTooltip,
        RestoreTooltip,
#endif
        CloseTooltip,
        EditorFileTooltip,
        EditorUndoTooltip,
        EditorRedoTooltip,
        EditorDocumentTabsTooltip,
        EditorConsoleTooltip,
        EditorConstructionTreeTooltip,
        EditorSettingsTooltip,
        NewTabTooltip,
#ifndef OURPAINT_WASM
        ReturnToMainTooltip,
#endif
        TabRename,
#ifndef OURPAINT_WASM
        TabDelete,
#endif
        TabClose,
        TabCloseOthers,
        TabCloseLeft,
        TabCloseRight,
        TabCloseAll,
#ifndef OURPAINT_WASM
        TabDetach,
#endif
        SketchingTools,
        AppearanceTools,
        SettingsGeneralCategory,
        SettingsSnapCategory,
        SettingsNotifications,
        SettingsHideConstraintRendering,
        SettingsSolver,
        SolverNewton,
        SolverNewtonGauss,
        DegreesOfFreedom,
        SettingsLanguage,
        SettingsTheme,
        SettingsThemeMain,
        SettingsThemeDark,
        SettingsThemeLight,
#ifndef OURPAINT_WASM
        SettingsDefaultScriptsDirectory,
        SettingsDefaultProjectsDirectory,
#endif
        SettingsGrid,
        SettingsSnap,
        SettingsGridStep,
        SettingsSnapStep,
        SettingsAutoConstraints,
        SettingsCoincident,
        SettingsRays,
        SettingsParallel,
        SettingsPerpendicular,
        SettingsTangent,
        SettingsConcentric,
        SettingsCollinear,
        SettingsMidpoint,
        SettingsQuadrants,
        SettingsHorizontal,
        SettingsVertical,
#ifndef OURPAINT_WASM
        SettingsSelectDirectory,
#endif
        FileOpen,
        FileCreate,
        FileExport,
        FileScript,
#ifndef OURPAINT_WASM
        FileSave,
        FileSaveAll,
#else
        FileDownload,
        FileDownloadAll,
        DownloadDocumentPrompt,
        DownloadAllDocumentsPrompt,
#endif
        ExportPng,
        ExportJpg,
        ExportPdf,
        ExportSvg,
        ExportOurPaint,
        AboutApplication,
        InDevelopmentPlaceholder,
        NotificationToolSelected,
        NotificationDocumentOpened,
        NotificationDocumentCreated,
#ifndef OURPAINT_WASM
        NotificationDocumentRemoved,
#endif
        NotificationDocumentRenamed,
        NotificationDocumentClosed,
        NotificationUndoRequested,
        NotificationRedoRequested,
#ifndef OURPAINT_WASM
        FileAssociationTitle,
        FileAssociationPrompt,
        FileAssociationDontAskAgain,
        FileAssociationRegister,
        FileAssociationNotNow,
        FileAssociationFailed
#endif
    };

    enum class UiLanguage {
        English,
        Russian,
        Belarusian
    };
}

#endif // OURPAINT_UI_LOCALIZATIONTYPES_H
