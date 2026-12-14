add_library(ourpaint_demo STATIC
        ../Core/Geometry/GeometryTypes.cc
        ../Core/Geometry/GeometryTypes.h
        ../Core/Scene/Scene.cc
        ../Core/Scene/Scene.h
        ../Render/ViewportWidget.cc
        ../Render/ViewportWidget.h
        DocumentPaths.cc
        DocumentPaths.h
        DocumentHistory.cc
        DocumentHistory.h
        SettingsStore.cc
        SettingsStore.h
        UIController.cc
        UIController.h
)

target_include_directories(ourpaint_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR})
target_link_libraries(ourpaint_demo PUBLIC OurPaint::UI)
ourpaint_enable_warnings(ourpaint_demo)

qt_add_executable(OurPaintApp EntryPoint.cc)
target_link_libraries(OurPaintApp PRIVATE ourpaint_demo)
ourpaintConfigureExecutable(OurPaintApp)
set_target_properties(OurPaintApp PROPERTIES WIN32_EXECUTABLE TRUE)

ourpaint_enable_warnings(OurPaintApp)


include(GNUInstallDirs)

install(TARGETS OurPaintApp
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(NOT OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
    if(Qt6_VERSION VERSION_LESS "6.5")
        set(ourpaint_deploy_script_arg FILENAME_VARIABLE)
    else()
        set(ourpaint_deploy_script_arg OUTPUT_SCRIPT)
    endif()

    set(ourpaint_deploy_options "")
    if(Qt6_VERSION VERSION_LESS "6.5" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        # Qt 6.4 does not bundle Linux runtime dependencies.
        list(APPEND ourpaint_deploy_options NO_UNSUPPORTED_PLATFORM_ERROR)
    endif()

    qt_generate_deploy_app_script(
            TARGET OurPaintApp
            ${ourpaint_deploy_script_arg} ourpaint_deploy_script
            ${ourpaint_deploy_options}
    )
    install(SCRIPT "${ourpaint_deploy_script}")
endif()
