qt_add_executable(ourpaint_ui_tests
        MainWindowTests.cc
)

target_link_libraries(ourpaint_ui_tests PRIVATE
        ourpaint_ui
        Qt6::Test
)

ourpaintConfigureExecutable(ourpaint_ui_tests)
ourpaint_enable_warnings(ourpaint_ui_tests)

add_test(NAME start_page_launch
        COMMAND ourpaint_ui_tests startPageIsVisibleOnLaunch
)
add_test(NAME editor_document_tab
        COMMAND ourpaint_ui_tests editorShowsDocumentTab
)

add_test(NAME notification_screens
        COMMAND ourpaint_ui_tests notificationFollowsOwnerScreen
)
set_tests_properties(notification_screens PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen:configfile=NotificationScreens.json"
)

set_tests_properties(start_page_launch editor_document_tab PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
