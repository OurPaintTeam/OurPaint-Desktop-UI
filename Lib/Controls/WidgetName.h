#ifndef OURPAINT_UI_WIDGETNAME_H
#define OURPAINT_UI_WIDGETNAME_H

#include <QString>

class QObject;
class QWidget;

namespace UI {
    // Object names are stable identifiers for lookup and diagnostics, not user-facing text.
    enum class WidgetName {
        MainWindow,
#ifndef OURPAINT_WASM
        LightEditorWindow,
#endif
#ifndef OURPAINT_WASM
        PageStack,
        StartPage,
#endif
        EditorPage,
#ifndef OURPAINT_WASM
        LightEditorPage,
#endif
        WindowTitleBar,
#ifndef OURPAINT_WASM
        TopBarLight,
        TopBarStart,
#endif
        EditorTopBar,
        WindowTitle,
        Workspace,
        RenderHost,
        RenderCanvas,
        ResponsiveToolStrip,
        ResponsiveToolStripOverflowPanel,
        ResponsiveToolStripSeparator,
#ifndef OURPAINT_WASM
        DocumentLoader,
        DocumentNameInput,
        DocumentLoaderSeparator,
        ProjectSearchInput,
        DocumentList,
        DocumentListScrollArea,
        DocumentListViewport,
        DocumentListScrollBar,
        EmptyDocumentList,
        NoMatchingProjects,
        DocumentFile,
        DocumentFileName,
        DocumentFileNameInput,
        DocumentFilePath,
#endif
        PageMainWidget,
        StatisticsPanel,
        DocumentTabs,
        TabContextMenu,
        DocumentTab,
#ifndef OURPAINT_WASM
        DocumentTabDragPlaceholder,
        FloatingDocumentTabPreview,
#endif
        DocumentTabNameButton,
        DocumentTabCloseButton,
        RenameTabLineEdit,
        ToolNavigation,
        Tools,
        ToolStack,
        SketchingToolsPage,
        AppearanceToolsPage,
        SketchingNavigationButton,
        AppearanceNavigationButton,
        DofLabel,
        DofValue,
        BaseMenu,
        BaseToolsMenu,
        LineMenu,
        CircleMenu,
        ArcMenu,
        BaseConstraintMenu,
        DistanceMenu,
        CurvatureMenu,
        OrientationMenu,
        BaseFramelessPanel,
        PanelTitleBar,
        PanelTitleSeparator,
        PanelTitle,
        PanelCloseButton,
        PanelCentralWidget,
        SettingsPanel,
        SettingsContentStack,
        SettingsGeneralCategoryButton,
        SettingsSnapCategoryButton,
        SettingsGeneralPage,
        SettingsSnapPage,
        SettingsCategoriesScrollBar,
        SettingsInformationScrollBar,
#ifndef OURPAINT_WASM
        SettingsScriptsDirectoryTitle,
        SettingsProjectsDirectoryTitle,
        SettingsScriptsDirectoryCard,
        SettingsProjectsDirectoryCard,
        SettingsScriptsPathLabel,
        SettingsProjectsPathLabel,
        SettingsScriptsDirectoryButton,
        SettingsProjectsDirectoryButton,
#endif
        SettingsNotificationsCheckBox,
        SettingsHideConstraintRenderingCheckBox,
        SettingsSolverLabel,
        SettingsSolverCombo,
        SettingsLanguageLabel,
        SettingsLanguageCombo,
        SettingsThemeLabel,
        SettingsThemeCombo,
        SettingsGridCheckBox,
        SettingsSnapCheckBox,
        SettingsGridStepLabel,
        SettingsGridStepSlider,
        SettingsGridStepInput,
        SettingsGridStepControls,
        SettingsSnapStepLabel,
        SettingsSnapStepSlider,
        SettingsSnapStepInput,
        SettingsSnapStepControls,
        SettingsAutoConstraintsCheckBox,
        SettingsConstraintControls,
        SettingsGridStepCard,
        SettingsSnapStepCard,
        SettingsConstraintOptionsCard,
        SettingsCoincidentCheckBox,
        SettingsRaysCheckBox,
        SettingsParallelCheckBox,
        SettingsPerpendicularCheckBox,
        SettingsTangentCheckBox,
        SettingsConcentricCheckBox,
        SettingsCollinearCheckBox,
        SettingsMidpointCheckBox,
        SettingsQuadrantsCheckBox,
        SettingsHorizontalCheckBox,
        SettingsVerticalCheckBox,
#ifndef OURPAINT_WASM
        DocumentDeleteConfirmationPanel,
#endif
#ifdef OURPAINT_WASM
        DownloadConfirmationPanel,
        DownloadConfirmationPrompt,
#endif
#ifndef OURPAINT_WASM
        DocumentSaveConfirmationPrompt,
        DocumentSavePathPanel,
        UnsavedChangesPanel,
        FileAssociationPanel,
        FileAssociationPrompt,
        FileAssociationDontAskAgainCheckBox,
        FileAssociationDontAskAgainLabel,
        FileAssociationRegisterButton,
        FileAssociationNotNowButton,
        DocumentSavePathLabel,
        DocumentSavePathInput,
        DocumentSavePathDirectoryButton,
        DocumentSavePathError,
#endif
        ConstraintToolTipPanel,
        ConstraintToolTipPreview,
        ConstraintToolTipContent,
        ConstraintToolTipName,
        ConstraintToolTipDescription,
        ConstraintToolTipShortcutTitle,
        ConstraintToolTipShortcutValue,
        ParameterInputPanel,
        ParameterNameLabel,
        ParameterValueInput,
        SettingsCategories,
        SettingsInformation,
        ConstructionTreeScrollBar,
        ConstructionTreePanel,
        ConstructionTree,
        ConsolePanel,
        Console,
        ConsoleScrollBar,
        FileMenu,
        ExportMenu,
        AboutMenu,
        AboutApplicationPanel,
        AboutApplicationContent,
#ifndef OURPAINT_WASM
        WelcomePanel,
        WelcomeTitle,
        RecentProjectsTitle,
#endif
        NotificationToast
    };

    QString objectNameFor(WidgetName widgetName);
    void assignObjectName(QObject& object, const QString& name);
    void setWidgetName(QWidget& widget, WidgetName widgetName);
}

#endif // OURPAINT_UI_WIDGETNAME_H
