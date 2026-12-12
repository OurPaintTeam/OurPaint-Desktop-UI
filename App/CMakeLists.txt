set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui Network OpenGLWidgets Svg)

include(GNUInstallDirs)

if (WIN32)
    set(APP_ICON_RC "${CMAKE_CURRENT_SOURCE_DIR}/app_icon.rc")
    set_source_files_properties(${APP_ICON_RC} PROPERTIES LANGUAGE RC)
endif()

add_executable(OurPaintApp WIN32
        main.cc
        Render.cc
        Render.h
        RenderWidget.cc
        RenderWidget.h
        Controller.cc
        Controller.h
        ${APP_ICON_RC}

)

target_link_libraries(OurPaintApp PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::OpenGLWidgets
        Qt6::Widgets
        Qt6::Network
        OurPaint::UI
)

if (MSVC)
    target_compile_options(OurPaintApp PRIVATE /W4 /permissive-)
else()
    target_compile_options(OurPaintApp PRIVATE -Wall -Wextra -Wpedantic)
endif()

install(TARGETS OurPaintApp
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)