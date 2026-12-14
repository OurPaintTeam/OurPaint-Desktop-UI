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
    qt_generate_deploy_app_script(
            TARGET OurPaintApp
            OUTPUT_SCRIPT ourpaint_deploy_script
    )
    install(SCRIPT "${ourpaint_deploy_script}")
endif()
