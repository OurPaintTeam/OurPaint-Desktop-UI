if(NOT EMSCRIPTEN)
    message(FATAL_ERROR "AppWeb must be configured with the Emscripten toolchain.")
endif()

qt_add_executable(OurPaintWebApp
        EntryPoint.cc
        Render/ViewportWindow.cc
        Render/ViewportWindow.h
)

target_link_libraries(OurPaintWebApp PRIVATE OurPaint::UI Qt6::OpenGL)
ourpaintConfigureExecutable(OurPaintWebApp)
ourpaint_enable_warnings(OurPaintWebApp)
