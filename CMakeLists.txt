cmake_minimum_required(VERSION 3.22)

option(OURPAINT_STATIC_BUILD "Build a standalone Windows executable with static Qt and C++ runtimes" OFF)
if(OURPAINT_STATIC_BUILD)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(OurPaintDesktopUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets OpenGLWidgets Svg LinguistTools)

get_target_property(OURPAINT_QT_LIBRARY_TYPE Qt6::Core TYPE)
if(OURPAINT_STATIC_BUILD)
    if(NOT WIN32)
        message(FATAL_ERROR "OURPAINT_STATIC_BUILD supports Windows only.")
    endif()
    if(NOT OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
        message(FATAL_ERROR "OURPAINT_STATIC_BUILD requires a static Qt kit. Run Scripts/BuildStandaloneWindows.ps1 or set CMAKE_PREFIX_PATH to a static Qt installation.")
    endif()
endif()

function(ourpaintConfigureExecutable target)
    if(OURPAINT_STATIC_BUILD AND MINGW)
        target_link_options(${target} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    if(OURPAINT_QT_LIBRARY_TYPE STREQUAL "STATIC_LIBRARY")
        qt_import_plugins(${target} INCLUDE Qt6::QSvgIconPlugin Qt6::QSvgPlugin Qt6::QGifPlugin)
    endif()
endfunction()

function(ourpaint_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_subdirectory(Lib)
add_subdirectory(App)

option(BUILD_TESTING "Build the OurPaint UI tests" OFF)
if(BUILD_TESTING)
    enable_testing()
    find_package(Qt6 6.4 REQUIRED COMPONENTS Test)
    add_subdirectory(Tests)
endif()
