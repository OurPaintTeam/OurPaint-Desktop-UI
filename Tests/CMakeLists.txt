qt_add_executable(ourpaint_tool_strip_tests ResponsiveToolStripTests.cc)
target_link_libraries(ourpaint_tool_strip_tests PRIVATE ourpaint_ui Qt6::Test)
ourpaintConfigureExecutable(ourpaint_tool_strip_tests)

qt_add_executable(ourpaint_logger_tests ApplicationLoggerTests.cc)
target_link_libraries(ourpaint_logger_tests PRIVATE ourpaint_ui Qt6::Test)
ourpaintConfigureExecutable(ourpaint_logger_tests)
ourpaint_enable_warnings(ourpaint_logger_tests)
add_test(NAME application_logger_sessions COMMAND ourpaint_logger_tests)
set_tests_properties(application_logger_sessions PROPERTIES TIMEOUT 90)

qt_add_executable(ourpaint_ui_tests
        MainWindowTests.cc
)

target_link_libraries(ourpaint_ui_tests PRIVATE
        ourpaint_ui
        Qt6::Test
)

ourpaintConfigureExecutable(ourpaint_ui_tests)

# Building this target must also provide every executable registered with CTest.
add_dependencies(ourpaint_ui_tests ourpaint_tool_strip_tests ourpaint_logger_tests)

# CTest runs these tests headlessly with QT_QPA_PLATFORM=offscreen.
if(OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
    if(NOT TARGET Qt6::QOffscreenIntegrationPlugin)
        message(FATAL_ERROR "The static Qt kit must provide the offscreen platform plugin for UI tests.")
    endif()
    qt_import_plugins(ourpaint_ui_tests INCLUDE Qt6::QOffscreenIntegrationPlugin)
    qt_import_plugins(ourpaint_tool_strip_tests INCLUDE Qt6::QOffscreenIntegrationPlugin)
endif()
ourpaint_enable_warnings(ourpaint_ui_tests)
ourpaint_enable_warnings(ourpaint_tool_strip_tests)

add_test(NAME responsive_tool_strip COMMAND ourpaint_tool_strip_tests)
set_tests_properties(responsive_tool_strip PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME construction_tree_documents
        COMMAND ourpaint_ui_tests constructionTreeStartsEmpty constructionTreeFollowsDocument constructionTreeReleasesBindings
)
set_tests_properties(construction_tree_documents PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME start_page_launch
        COMMAND ourpaint_ui_tests startPageIsVisibleOnLaunch
)
add_test(NAME first_frame_waiter
        COMMAND ourpaint_ui_tests frameCompletesWaitOnce timeoutCompletesWaitOnce cancelledWaitStaysSilent
                destroyedRenderCancelsWait replacementIgnoresOldFrames
)
add_test(NAME editor_window_lifecycle
        COMMAND ourpaint_ui_tests frameBeforePageTransition returnToStartCancelsWait
                replacementRevealsPendingEditor replacementDiscardsQueuedTimeout
                replacementDuringRevealWaitsForNewFrame readyRenderReleasesWaitWithoutReopening approvedCloseBlocksNotifications
                approvedCloseSurvivesFirstFrame rejectedCloseAllowsFirstFrame
)
set_tests_properties(first_frame_waiter editor_window_lifecycle PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME editor_document_tab
        COMMAND ourpaint_ui_tests editorShowsDocumentTab
)
add_test(NAME sketch_action_availability COMMAND ourpaint_ui_tests distanceRespectsAvailability)
add_test(NAME tool_shortcut_context
        COMMAND ourpaint_ui_tests toolShortcutsFollowPage hiddenEditorDisablesToolShortcuts shortcutSettersPreserveBindings
)
add_test(NAME diameter_shortcut COMMAND ourpaint_ui_tests diameterShortcutFollowsPageAndAvailability)
add_test(NAME undo_redo_shortcuts_opt_in COMMAND ourpaint_ui_tests undoRedoShortcutsAreOptIn)
set_tests_properties(sketch_action_availability tool_shortcut_context diameter_shortcut undo_redo_shortcuts_opt_in PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME settings_step_controls
        COMMAND ourpaint_ui_tests stepSettingsStayIndependent stepControlsKeepLabelsAndToggles
)
set_tests_properties(settings_step_controls PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME main_render_window_lifetime
        COMMAND ourpaint_ui_tests mainRenderWindowLifetime
)
add_test(NAME light_editor_render_window_lifetime
        COMMAND ourpaint_ui_tests lightEditorRenderWindowLifetime rejectedLightEditorReleasesRender
)
add_test(NAME light_editor_action_routing
        COMMAND ourpaint_ui_tests lightEditorActionsFollowDocument reopenedLightEditorRoutesOnce
)
set_tests_properties(light_editor_action_routing PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME dialog_ownership
        COMMAND ourpaint_ui_tests dialogsFollowDocumentWindow dialogsRejectInvalidOrDuplicateRequests approvedCloseBlocksDialogs
)
add_test(NAME download_dialog_outcomes COMMAND ourpaint_ui_tests downloadDialogOutcomes)
set_tests_properties(dialog_ownership download_dialog_outcomes PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME notification_screens
        COMMAND ourpaint_ui_tests notificationFollowsOwnerScreen
)
set_tests_properties(notification_screens PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        # These displays define their own 100% and 125% scales. Avoid multiplying both
        # ratios by the scale used to exercise the other tests in this process group.
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=NotificationScreens.json;QT_SCALE_FACTOR=1"
)

set_tests_properties(start_page_launch editor_document_tab
        main_render_window_lifetime light_editor_render_window_lifetime PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

add_test(NAME console_submission
        COMMAND ourpaint_ui_tests consoleSubmitsToCurrentDocument consolePreservesUnavailableInput
)
set_tests_properties(console_submission PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_context_menu COMMAND ourpaint_ui_tests tabContextMenuClosesSnapshot)
set_tests_properties(tab_context_menu PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_detachment
        COMMAND ourpaint_ui_tests detachWaitsForConfirmation rejectedDetachPreservesTabOrder hostCanConfirmDetachImmediately
)
set_tests_properties(tab_detachment PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_test(NAME linux_window_corners COMMAND ourpaint_ui_tests linuxWindowCorners)
    set_tests_properties(linux_window_corners PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.25"
    )
    if(DEFINED ENV{WAYLAND_DISPLAY} OR DEFINED ENV{DISPLAY})
        add_test(NAME linux_editor_window COMMAND ourpaint_ui_tests linuxEditorWindow)
        add_test(NAME linux_overflow_panel COMMAND ourpaint_ui_tests linuxOverflowPanelCorners)
    endif()
endif()

add_test(NAME translation_catalog COMMAND ourpaint_ui_tests languageRefreshesBindings)
set_tests_properties(translation_catalog PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME resize_geometry COMMAND ourpaint_ui_tests resizeKeepsOppositeEdges)
set_tests_properties(resize_geometry PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME panel_visibility COMMAND ourpaint_ui_tests panelVisibilitySharesPlacement)
set_tests_properties(panel_visibility PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME file_selection COMMAND ourpaint_ui_tests fileSelectionPreservesSuppliedPath)
set_tests_properties(file_selection PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME console_input_range COMMAND ourpaint_ui_tests historySurvivesEdits)
set_tests_properties(console_input_range PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tooltip_preview COMMAND ourpaint_ui_tests tooltipPlaybackFollowsVisibility)
set_tests_properties(tooltip_preview PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME save_as COMMAND ourpaint_ui_tests saveAsUsesActiveTab)
set_tests_properties(save_as PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME drag_cancel COMMAND ourpaint_ui_tests escapeRestoresDragSource)
set_tests_properties(drag_cancel PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME project_list COMMAND ourpaint_ui_tests projectRowsAreVirtualized)
set_tests_properties(project_list PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME pending_view COMMAND ourpaint_ui_tests pendingViewShowsStatus)
set_tests_properties(pending_view PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME compiled_button_styles COMMAND ourpaint_ui_tests compiledButtonStyles)
set_tests_properties(compiled_button_styles PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME style_generator COMMAND "${CMAKE_COMMAND}"
        "-Dscratch=${CMAKE_CURRENT_BINARY_DIR}/style-test" -P "${CMAKE_CURRENT_SOURCE_DIR}/StyleGenerator.cmake")

# Keep timing out of the default test run. Use a fresh process for each workload.
qt_add_executable(ourpaint_ui_benchmark EXCLUDE_FROM_ALL UiBenchmark.cc)
target_link_libraries(ourpaint_ui_benchmark PRIVATE ourpaint_ui)
ourpaintConfigureExecutable(ourpaint_ui_benchmark)
ourpaint_enable_warnings(ourpaint_ui_benchmark)

if(OURPAINT_UI_EXPERIMENTAL_RHI)
    qt_add_executable(ourpaint_navigation_tests NavigationLayerTests.cc)
    target_link_libraries(ourpaint_navigation_tests PRIVATE ourpaint_ui Qt6::Test Qt6::GuiPrivate)
    ourpaintConfigureExecutable(ourpaint_navigation_tests)
    ourpaint_enable_warnings(ourpaint_navigation_tests)
    if(OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
        qt_import_plugins(ourpaint_navigation_tests INCLUDE Qt6::QOffscreenIntegrationPlugin)
    endif()
    add_dependencies(ourpaint_ui_tests ourpaint_navigation_tests)
    add_test(NAME navigation_layer COMMAND ourpaint_navigation_tests)
    set_tests_properties(navigation_layer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

add_test(NAME ui_callback_lifetime COMMAND ourpaint_ui_tests callbacksAndDocumentText)
set_tests_properties(ui_callback_lifetime PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME ui_update_invalidation COMMAND ourpaint_ui_tests uiUpdateInvalidation)
set_tests_properties(ui_update_invalidation PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

qt_add_executable(ourpaint_ui_consumer Consumer/Main.cc)
target_link_libraries(ourpaint_ui_consumer PRIVATE OurPaint::UI)
ourpaintConfigureExecutable(ourpaint_ui_consumer)
if(OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
    qt_import_plugins(ourpaint_ui_consumer INCLUDE Qt6::QOffscreenIntegrationPlugin)
endif()
add_dependencies(ourpaint_ui_tests ourpaint_ui_consumer)
add_test(NAME public_header_consumer COMMAND ourpaint_ui_consumer)
set_tests_properties(public_header_consumer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_in_place_reorder COMMAND ourpaint_ui_tests tabInPlaceReorder)
set_tests_properties(tab_in_place_reorder PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME document_command_state COMMAND ourpaint_ui_tests commandsFollowDocument)
set_tests_properties(document_command_state PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_strip_snapshot COMMAND ourpaint_ui_tests tabSnapshotLifetime)
set_tests_properties(tab_strip_snapshot PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_strip_fractional_dpr COMMAND ourpaint_ui_tests tabSnapshotLifetime)
set_tests_properties(tab_strip_fractional_dpr PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1.25")

add_test(NAME icon_pixmap_budget COMMAND ourpaint_ui_tests iconPixmapsAreBounded)
set_tests_properties(icon_pixmap_budget PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME light_action_initialization COMMAND ourpaint_ui_tests lightActionsStartWithHostState)
set_tests_properties(light_action_initialization PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME menu_indicators COMMAND ourpaint_ui_tests menuIndicatorsReflectState)
set_tests_properties(menu_indicators PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME recent_popup_bounds COMMAND ourpaint_ui_tests recentPopupFitsScreen)
set_tests_properties(recent_popup_bounds PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME project_row_actions COMMAND ourpaint_ui_tests projectRowActions)
set_tests_properties(project_row_actions PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME tab_keyboard COMMAND ourpaint_ui_tests tabKeyboard)
set_tests_properties(tab_keyboard PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME svg_mask_reuse COMMAND ourpaint_ui_tests svgMaskReuse)
set_tests_properties(svg_mask_reuse PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

add_test(NAME themed_svg_icons COMMAND ourpaint_ui_tests themedSvgIcons)
set_tests_properties(themed_svg_icons PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
