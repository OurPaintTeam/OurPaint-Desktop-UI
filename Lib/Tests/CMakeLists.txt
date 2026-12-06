include(CTest)
find_package(Qt6 6.4 REQUIRED COMPONENTS Test Widgets OpenGL Svg Network)
qt_standard_project_setup()

function(add_ourpaint_qt_test target)
    add_executable(${target} ${ARGN})
    target_link_libraries(${target} PRIVATE Qt6::Test)
    target_compile_features(${target} PRIVATE cxx_std_17)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 30
    )
endfunction()

add_ourpaint_qt_test(test_document_registry unit/test_document_registry.cpp)
target_link_libraries(test_document_registry PRIVATE OurPaint::UI Qt6::Widgets)

add_ourpaint_qt_test(test_ui_widgets widgets/test_ui_widgets.cpp)
target_link_libraries(test_ui_widgets PRIVATE OurPaint::UI Qt6::Widgets)

add_ourpaint_qt_test(test_dragdrop_widgets widgets/test_dragdrop_widgets.cpp)
target_link_libraries(test_dragdrop_widgets PRIVATE OurPaint::UI Qt6::Widgets)