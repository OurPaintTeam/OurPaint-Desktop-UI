set(APP_RENDER_SOURCES
        Render/GridRenderThread.cc
        Render/GridRenderThread.h
        Render/ViewportWindow.cc
        Render/ViewportWindow.h
        # Retain the inactive QOpenGLWidget implementation for comparison.
        Render/ViewportWidget.cc
        Render/ViewportWidget.h
)

set(APP_SOURCES
        Documents/DocumentPaths.cc
        Documents/DocumentPaths.h
        Settings/SettingsStore.cc
        Settings/SettingsStore.h
        Application/ProjectFileAssociation.cc
        Application/ProjectFileAssociation.h
        Application/ProjectFileAssociationManager.cc
        Application/ProjectFileAssociationManager.h
        Application/UIController.cc
        Application/UIController.h
)

add_library(ourpaint_demo STATIC
        ${APP_RENDER_SOURCES}
        ${APP_SOURCES}
)

target_include_directories(ourpaint_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR})
target_link_libraries(ourpaint_demo PUBLIC OurPaint::UI Qt6::OpenGL)
ourpaint_enable_warnings(ourpaint_demo)

qt_add_executable(OurPaintApp EntryPoint.cc)
target_link_libraries(OurPaintApp PRIVATE ourpaint_demo)
ourpaintConfigureExecutable(OurPaintApp)
set_target_properties(OurPaintApp PROPERTIES WIN32_EXECUTABLE TRUE)

ourpaint_enable_warnings(OurPaintApp)

if(WIN32)
    set(OURPAINT_ICON_RESOURCE_PATH "${CMAKE_SOURCE_DIR}/Lib/Resources/Icons/Logo/Logo.ico")
    configure_file(AppIcon.rc.in AppIcon.rc @ONLY)
    target_sources(OurPaintApp PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/AppIcon.rc")
    target_link_libraries(OurPaintApp PRIVATE shell32)
endif()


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
