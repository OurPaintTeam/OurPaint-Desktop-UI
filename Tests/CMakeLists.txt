function(ourpaint_add_test target source dependency)
    qt_add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE ${dependency} Qt6::Test)
    ourpaintConfigureExecutable(${target})
    if(OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
        qt_import_plugins(${target} INCLUDE Qt6::QOffscreenIntegrationPlugin)
    endif()
    ourpaint_enable_warnings(${target})

    add_test(NAME ${target} COMMAND ${target} ${ARGN} -o -,txt)
    set_tests_properties(${target} PROPERTIES
            ENVIRONMENT "QT_FORCE_STDERR_LOGGING=1;QT_QPA_FONTDIR=${PROJECT_SOURCE_DIR}/Lib/Resources/Fonts"
            TIMEOUT 60)
    if(WIN32)
        get_filename_component(compiler_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
        set_tests_properties(${target} PROPERTIES ENVIRONMENT_MODIFICATION
                "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;PATH=path_list_prepend:${compiler_bin}")
    endif()
endfunction()

ourpaint_add_test(OurPaintUiTests UiTests.cc OurPaint::UI -platform offscreen)
if(TARGET ourpaint_demo)
    # The demo creates QOpenGLWidget, which needs a window system with OpenGL.
    ourpaint_add_test(OurPaintAppTests AppTests.cc ourpaint_demo)
endif()
