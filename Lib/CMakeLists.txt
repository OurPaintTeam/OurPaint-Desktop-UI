set(UI_ACTION_SOURCES
        Actions/ActionCatalog.cc
        Actions/ActionCatalog.h
        Actions/ActionSystem.cc
        Actions/ActionSystem.h
        Actions/ActionTypes.h
)

set(UI_APPLICATION_SOURCES
        Application/UIControlTypes.h
        Application/UIManager.cc
        Application/UIManager.h
)

set(UI_DOCUMENT_HEADERS
        Documents/DocumentFileInfo.h
        Documents/DocumentInfo.h
        Documents/UnsavedChangesChoice.h
)

set(UI_DIAGNOSTIC_SOURCES
        Diagnostics/ApplicationLogger.cc
        Diagnostics/ApplicationLogger.h
)

set(UI_CONTROL_SOURCES
        Controls/ButtonName.h
        Controls/SketchToolTypes.cc
        Controls/SketchToolTypes.h
        Controls/ToolActionButton.cc
        Controls/ToolActionButton.h
        Controls/ToolMenuButton.cc
        Controls/ToolMenuButton.h
        Controls/ConstraintMenuButton.cc
        Controls/ConstraintMenuButton.h
        Controls/PlainToolTip.h
        Controls/ToolButton.cc
        Controls/ToolButton.h
        Controls/WidgetName.cc
        Controls/WidgetName.h
)

set(UI_RESOURCE_SOURCES
        Resources/ResourceInitializer.cc
        Resources/ResourceInitializer.h
)

set(UI_RENDER_SOURCES
        Render/RenderHostWidget.cc
        Render/RenderHostWidget.h
)

set(UI_LOCALIZATION_SOURCES
        Localization/TextCatalog.cc
        Localization/TextCatalog.h
        Localization/TranslationManager.cc
        Localization/TranslationManager.h
        Localization/LocalizationTypes.h
)

set(UI_SETTINGS_SOURCES
        Settings/SettingsData.cc
        Settings/SettingsData.h
)

set(UI_MODEL_SOURCES
        Models/ConstructionTreeModel.cc
        Models/ConstructionTreeModel.h
)

set(UI_APPEARANCE_SOURCES
        Appearance/Metrics.h
        Appearance/Metrics/DialogMetrics.h
        Appearance/Metrics/GeometryMetrics.h
        Appearance/Metrics/MenuMetrics.h
        Appearance/Metrics/NotificationMetrics.h
        Appearance/Metrics/SettingsMetrics.h
        Appearance/Metrics/StartPageMetrics.h
        Appearance/Metrics/TabMetrics.h
        Appearance/Metrics/TimingMetrics.h
        Appearance/Metrics/ToolMetrics.h
        Appearance/Metrics/TypographyMetrics.h
        Appearance/Metrics/WindowMetrics.h
        Appearance/Metrics/WorkspaceMetrics.h
        Appearance/IconPixmapCache.cc
        Appearance/IconPixmapCache.h
        Appearance/NavigationSurface.cc
        Appearance/NavigationSurface.h
        Appearance/AppTheme.cc
        Appearance/AppTheme.h
        Appearance/AppStyle.cc
        Appearance/AppStyle.h
)

set(UI_WINDOW_CHROME_SOURCES
        Windows/Chrome/FramelessWindow.cc
        Windows/Chrome/FramelessWindow.h
        Windows/Chrome/ResizeGeometry.h
        Windows/Chrome/FramelessBehavior.cc
        Windows/Chrome/FramelessBehavior.h
        Windows/Chrome/IWindowChrome.h
        Windows/Chrome/WindowTitleBar.cc
        Windows/Chrome/WindowTitleBar.h
        Windows/Chrome/TopBarStart.cc
        Windows/Chrome/TopBarStart.h
        Windows/Chrome/EditorTopBar.cc
        Windows/Chrome/EditorTopBar.h
)

set(UI_PAGE_SOURCES
        Pages/BasePage.cc
        Pages/BasePage.h
        Pages/BaseEditorPage.cc
        Pages/BaseEditorPage.h
        Pages/StartPage.cc
        Pages/StartPage.h
        Pages/EditorPage.cc
        Pages/EditorPage.h
)

set(UI_WINDOW_SOURCES
        Windows/BaseWindow.cc
        Windows/BaseWindow.h
        Windows/FileSelection.cc
        Windows/FileSelection.h
        Windows/FirstFrameWaiter.cc
        Windows/FirstFrameWaiter.h
        Windows/MainWindow.cc
        Windows/MainWindow.h
        Windows/WindowPlatform.h
)

if(NOT EMSCRIPTEN)
    list(APPEND UI_WINDOW_CHROME_SOURCES
            Windows/Chrome/TopBarLight.cc
            Windows/Chrome/TopBarLight.h
    )
    list(APPEND UI_PAGE_SOURCES
            Pages/LightEditorPage.cc
            Pages/LightEditorPage.h
    )
    list(APPEND UI_WINDOW_SOURCES
            Windows/LightEditorWindow.cc
            Windows/LightEditorWindow.h
    )
endif()

set(UI_WIDGET_SOURCES
        Widgets/WorkspaceWidget.cc
        Widgets/WorkspaceWidget.h
        Widgets/NotificationToast.cc
        Widgets/NotificationToast.h
        Widgets/NotificationManager.cc
        Widgets/NotificationManager.h
        Widgets/NotificationSeverity.h
        Widgets/ResponsiveToolStrip.cc
        Widgets/ResponsiveToolStrip.h
        Widgets/ResponsiveToolStripLayout.cc
        Widgets/ResponsiveToolStripLayout.h
        Widgets/ToolOverflowPanel.cc
        Widgets/ToolOverflowPanel.h
        Widgets/ThemePanelWidget.cc
        Widgets/ThemePanelWidget.h
)

set(UI_EDITOR_WIDGET_SOURCES
        Widgets/Editor/ToolNavigationWidget.cc
        Widgets/Editor/ToolNavigationWidget.h
        Widgets/Editor/TabDragSession.cc
        Widgets/Editor/TabDragSession.h
        Widgets/Editor/TabStripSlide.cc
        Widgets/Editor/TabStripSlide.h
        Widgets/Editor/TabPanelWidget.cc
        Widgets/Editor/TabPanelWidget.h
        Widgets/Editor/DocumentTabWidget.cc
        Widgets/Editor/DocumentTabWidget.h
        Widgets/Editor/RenameTabLineEdit.cc
        Widgets/Editor/RenameTabLineEdit.h
        Widgets/Editor/ToolsWidget.cc
        Widgets/Editor/ToolsWidget.h
        Widgets/Editor/StatisticsWidget.cc
        Widgets/Editor/StatisticsWidget.h
)

set(UI_PANEL_SOURCES
        Widgets/Panels/BaseFramelessPanel.cc
        Widgets/Panels/BaseFramelessPanel.h
        Widgets/Panels/SettingsPanel.cc
        Widgets/Panels/SettingsPanel.h
        Widgets/Panels/ModalPanel.cc
        Widgets/Panels/ModalPanel.h
        Widgets/Panels/FileAssociationPanel.cc
        Widgets/Panels/FileAssociationPanel.h
        Widgets/Panels/DocumentConfirmationPanel.cc
        Widgets/Panels/DocumentConfirmationPanel.h
        Widgets/Panels/UnsavedChangesPanel.cc
        Widgets/Panels/UnsavedChangesPanel.h
        Widgets/Panels/ParameterInputPanel.cc
        Widgets/Panels/ParameterInputPanel.h
        Widgets/Panels/ConstraintToolTipPanel.cc
        Widgets/Panels/ConstraintToolTipPanel.h
        Widgets/Panels/ConstructionTreePanel.cc
        Widgets/Panels/ConstructionTreePanel.h
        Widgets/Panels/ConsoleInputRange.h
        Widgets/Panels/ConsolePanel.cc
        Widgets/Panels/ConsolePanel.h
        Widgets/Panels/AboutApplicationPanel.cc
        Widgets/Panels/AboutApplicationPanel.h
)

if(EMSCRIPTEN)
    list(REMOVE_ITEM UI_PANEL_SOURCES
            Widgets/Panels/FileAssociationPanel.cc
            Widgets/Panels/FileAssociationPanel.h
    )
endif()

set(UI_MENU_SOURCES
        Menus/BaseMenu.cc
        Menus/BaseMenu.h
        Menus/BaseToolsMenu.cc
        Menus/BaseToolsMenu.h
        Menus/BaseConstraintMenu.cc
        Menus/BaseConstraintMenu.h
        Menus/FileMenu.cc
        Menus/FileMenu.h
        Menus/ExportMenu.cc
        Menus/ExportMenu.h
        Menus/RecentFilesMenu.cc
        Menus/RecentFilesMenu.h
        Menus/AboutMenu.cc
        Menus/AboutMenu.h
        Menus/LineMenu.cc
        Menus/LineMenu.h
        Menus/CircleMenu.cc
        Menus/CircleMenu.h
        Menus/ArcMenu.cc
        Menus/ArcMenu.h
        Menus/DistanceMenu.cc
        Menus/DistanceMenu.h
        Menus/CurvatureMenu.cc
        Menus/CurvatureMenu.h
        Menus/OrientationMenu.cc
        Menus/OrientationMenu.h
)

set(UI_START_WIDGET_SOURCES
        Widgets/Start/DocumentLoaderWidget.cc
        Widgets/Start/DocumentLoaderWidget.h
        Widgets/Start/ProjectListView.cc
        Widgets/Start/ProjectListView.h
        Widgets/Start/ProjectListModel.cc
        Widgets/Start/ProjectListModel.h
        Widgets/Start/WelcomeWidget.cc
        Widgets/Start/WelcomeWidget.h
)

set(UI_RESOURCE_FILES
        Resources/Resources_fonts.qrc
        Resources/Resources_icons.qrc
        Resources/Resources_videos.qrc
)

qt_add_library(ourpaint_ui STATIC
        ${UI_ACTION_SOURCES}
        ${UI_APPLICATION_SOURCES}
        ${UI_DOCUMENT_HEADERS}
        ${UI_DIAGNOSTIC_SOURCES}
        ${UI_CONTROL_SOURCES}
        ${UI_RESOURCE_SOURCES}
        ${UI_RENDER_SOURCES}
        ${UI_LOCALIZATION_SOURCES}
        ${UI_SETTINGS_SOURCES}
        ${UI_MODEL_SOURCES}
        ${UI_APPEARANCE_SOURCES}
        ${UI_WINDOW_CHROME_SOURCES}
        ${UI_PAGE_SOURCES}
        ${UI_WINDOW_SOURCES}
        ${UI_WIDGET_SOURCES}
        ${UI_EDITOR_WIDGET_SOURCES}
        ${UI_PANEL_SOURCES}
        ${UI_MENU_SOURCES}
        ${UI_START_WIDGET_SOURCES}
        ${UI_RESOURCE_FILES}
)

add_library(OurPaint::UI ALIAS ourpaint_ui)

target_compile_features(ourpaint_ui PUBLIC cxx_std_20)
target_include_directories(ourpaint_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
        INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../include>")
target_link_libraries(ourpaint_ui PUBLIC Qt6::Widgets Qt6::OpenGL PRIVATE Qt6::Svg)

set(style_dir "${CMAKE_CURRENT_SOURCE_DIR}/Appearance/Styles")
set(style_header "${CMAKE_CURRENT_BINARY_DIR}/generated/OurPaintStyle.generated.h")
add_custom_command(OUTPUT "${style_header}"
        COMMAND "${CMAKE_COMMAND}" "-Dinput=${style_dir}" "-Doutput=${style_header}"
                "-Dschema=${CMAKE_CURRENT_SOURCE_DIR}/Appearance/AppTheme.h"
                -P "${style_dir}/GenerateStyle.cmake"
        DEPENDS "${style_dir}/GenerateStyle.cmake" Appearance/AppTheme.h
                "${style_dir}/Buttons.style" "${style_dir}/Main.palette"
                "${style_dir}/Dark.palette" "${style_dir}/Light.palette"
        VERBATIM)
target_sources(ourpaint_ui PRIVATE "${style_header}")
target_include_directories(ourpaint_ui PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")

if(EMSCRIPTEN)
    target_compile_definitions(ourpaint_ui PUBLIC OURPAINT_WASM)
endif()

qt_add_translations(ourpaint_ui
        TS_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Translations/OurPaint_ru.ts"
                "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Translations/OurPaint_be.ts"
        SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/Localization/TextCatalog.cc"
                "${CMAKE_CURRENT_SOURCE_DIR}/Controls/SketchToolTypes.cc"
                "${CMAKE_CURRENT_SOURCE_DIR}/Models/ConstructionTreeModel.cc"
        QM_FILES_OUTPUT_VARIABLE OURPAINT_UI_TRANSLATION_QM_FILES
)

# CMake generates Resources_translations.qrc from the compiled .qm catalogs.
qt_add_resources(ourpaint_ui Resources_translations
        PREFIX "/OurPaint/Translations"
        BASE "${CMAKE_CURRENT_BINARY_DIR}"
        FILES ${OURPAINT_UI_TRANSLATION_QM_FILES}
)

if(WIN32 AND NOT EMSCRIPTEN)
    target_sources(ourpaint_ui PRIVATE Windows/Chrome/FramelessBehaviorWin.cc)
    target_link_libraries(ourpaint_ui PRIVATE dwmapi)
endif()

ourpaint_enable_warnings(ourpaint_ui)

option(OURPAINT_UI_EXPERIMENTAL_RHI "Build the opt-in desktop navigation surface with QRhiWidget" OFF)
if(OURPAINT_UI_EXPERIMENTAL_RHI)
    if(EMSCRIPTEN OR Qt6_VERSION VERSION_LESS 6.7 OR NOT TARGET Qt6::GuiPrivate)
        message(FATAL_ERROR "The experimental navigation surface needs desktop Qt 6.7+ and matching GuiPrivate headers. Disable OURPAINT_UI_EXPERIMENTAL_RHI for QPainter.")
    endif()
    find_package(Qt6 6.7 REQUIRED COMPONENTS ShaderTools)
    target_sources(ourpaint_ui PRIVATE Appearance/Rhi/NavigationLayer.cc Appearance/Rhi/PanelRenderer.cc Appearance/Rhi/PanelRenderer.h)
    target_link_libraries(ourpaint_ui PRIVATE Qt6::GuiPrivate)
    target_compile_definitions(ourpaint_ui PRIVATE OURPAINT_UI_EXPERIMENTAL_RHI)
    qt_add_shaders(ourpaint_ui ourpaint_panel_shaders
            PREFIX "/OurPaint/Rhi" BASE "${CMAKE_CURRENT_SOURCE_DIR}/Appearance/Rhi"
            FILES "${CMAKE_CURRENT_SOURCE_DIR}/Appearance/Rhi/panel.vert" "${CMAKE_CURRENT_SOURCE_DIR}/Appearance/Rhi/panel.frag")
endif()
