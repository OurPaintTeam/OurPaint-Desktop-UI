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
        Appearance/AppTheme.cc
        Appearance/AppTheme.h
        Appearance/AppStyle.cc
        Appearance/AppStyle.h
)

set(UI_WINDOW_CHROME_SOURCES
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
        Windows/MainWindow.cc
        Windows/MainWindow.h
)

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
        Widgets/ToolOverflowPanel.cc
        Widgets/ToolOverflowPanel.h
        Widgets/ThemePanelWidget.cc
        Widgets/ThemePanelWidget.h
)

set(UI_EDITOR_WIDGET_SOURCES
        Widgets/Editor/ToolNavigationWidget.cc
        Widgets/Editor/ToolNavigationWidget.h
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
        Widgets/Panels/ParameterInputPanel.cc
        Widgets/Panels/ParameterInputPanel.h
        Widgets/Panels/ConstraintToolTipPanel.cc
        Widgets/Panels/ConstraintToolTipPanel.h
        Widgets/Panels/ConstructionTreePanel.cc
        Widgets/Panels/ConstructionTreePanel.h
        Widgets/Panels/ConsolePanel.cc
        Widgets/Panels/ConsolePanel.h
        Widgets/Panels/AboutApplicationPanel.cc
        Widgets/Panels/AboutApplicationPanel.h
)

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
        Widgets/Start/DocumentFileWidget.cc
        Widgets/Start/DocumentFileWidget.h
        Widgets/Start/WelcomeWidget.cc
        Widgets/Start/WelcomeWidget.h
)

if(EMSCRIPTEN)
    list(APPEND UI_WINDOW_SOURCES
        Windows/WebFileDrop.cc
        Windows/WebFileDrop.h
    )
    list(APPEND UI_PANEL_SOURCES
        Widgets/Panels/DownloadConfirmationPanel.cc
        Widgets/Panels/DownloadConfirmationPanel.h
    )
else()
    list(APPEND UI_WINDOW_CHROME_SOURCES
        Windows/Chrome/FramelessWindow.cc
        Windows/Chrome/FramelessWindow.h
        Windows/Chrome/FramelessBehavior.cc
        Windows/Chrome/FramelessBehavior.h
        Windows/Chrome/IWindowChrome.h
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
    list(APPEND UI_DOCUMENT_HEADERS
        Documents/UnsavedChangesChoice.h
    )
    list(APPEND UI_PANEL_SOURCES
        Widgets/Panels/DocumentConfirmationPanel.cc
        Widgets/Panels/DocumentConfirmationPanel.h
        Widgets/Panels/FileAssociationPanel.cc
        Widgets/Panels/FileAssociationPanel.h
        Widgets/Panels/UnsavedChangesPanel.cc
        Widgets/Panels/UnsavedChangesPanel.h
    )
endif()

set(UI_RESOURCE_FILES
        Resources/Resources_fonts.qrc
        Resources/Resources_icons.qrc
        Resources/Resources_videos.qrc
)

if(EMSCRIPTEN)
    list(APPEND UI_RESOURCE_FILES Resources/Resources_icons_web.qrc)
else()
    list(APPEND UI_RESOURCE_FILES Resources/Resources_icons_desktop.qrc)
endif()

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
target_include_directories(ourpaint_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ourpaint_ui PUBLIC Qt6::Widgets Qt6::OpenGL PRIVATE Qt6::Svg)

if(EMSCRIPTEN)
    target_compile_definitions(ourpaint_ui PUBLIC OURPAINT_WASM)
endif()

set(translation_manager "${CMAKE_CURRENT_SOURCE_DIR}/Localization/TranslationManager.cc")
set(translation_catalogs
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Translations/OurPaint_ru.ts"
        "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Translations/OurPaint_be.ts"
)
qt_add_lupdate(ourpaint_ui
        TS_FILES ${translation_catalogs}
        SOURCES "${translation_manager}"
                "${CMAKE_CURRENT_SOURCE_DIR}/Controls/SketchToolTypes.cc"
                "${CMAKE_CURRENT_SOURCE_DIR}/Models/ConstructionTreeModel.cc"
)

include(Localization/PlatformTranslations.cmake)
set(platform_catalogs)
foreach(catalog IN LISTS translation_catalogs)
    get_filename_component(name "${catalog}" NAME)
    set(filtered "${CMAKE_CURRENT_BINARY_DIR}/Translations/${name}")
    ourpaint_filter_translations("${translation_manager}" "${catalog}" "${filtered}" "${EMSCRIPTEN}")
    list(APPEND platform_catalogs "${filtered}")
endforeach()
qt_add_lrelease(ourpaint_ui
        TS_FILES ${platform_catalogs}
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
