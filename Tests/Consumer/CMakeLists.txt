cmake_minimum_required(VERSION 3.22)
project(OurPaintUiConsumer LANGUAGES CXX)

set(OURPAINT_UI_SOURCE_DIR "" CACHE PATH "Path to an OurPaint Desktop UI checkout")
if(NOT EXISTS "${OURPAINT_UI_SOURCE_DIR}/Lib/CMakeLists.txt")
    message(FATAL_ERROR "Set OURPAINT_UI_SOURCE_DIR to an OurPaint Desktop UI checkout")
endif()

find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets)
set(BUILD_TESTING OFF)
add_subdirectory("${OURPAINT_UI_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/ourpaint" EXCLUDE_FROM_ALL)
if(TARGET OurPaintApp OR TARGET ourpaint_demo)
    message(FATAL_ERROR "The library consumer must not build the demo")
endif()

add_executable(ourpaint_consumer main.cc)
target_link_libraries(ourpaint_consumer PRIVATE OurPaint::UI)
enable_testing()
add_test(NAME OurPaintExternalConsumer COMMAND ourpaint_consumer -platform offscreen)
