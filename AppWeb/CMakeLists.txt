if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "AppWeb must be configured with the Emscripten toolchain.")
endif()

qt_add_executable(OurPaintWebApp
        MANUAL_FINALIZATION
        EntryPoint.cc
        Application/WebController.cc
        Application/WebController.h
        Render/ViewportWindow.cc
        Render/ViewportWindow.h
)

target_link_libraries(OurPaintWebApp PRIVATE OurPaint::UI Qt6::OpenGL)
ourpaintConfigureExecutable(OurPaintWebApp)
ourpaint_enable_warnings(OurPaintWebApp)
qt_finalize_target(OurPaintWebApp)

# Use Qt's generated launcher when the optional custom page is not present.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/OurPaintWebApp.html")
    configure_file(OurPaintWebApp.html "${CMAKE_CURRENT_BINARY_DIR}/OurPaintWebApp.html" COPYONLY)
endif()
configure_file("${PROJECT_SOURCE_DIR}/Lib/Resources/Icons/Logo/Logo.svg"
        "${CMAKE_CURRENT_BINARY_DIR}/ourpaint.svg" COPYONLY)
