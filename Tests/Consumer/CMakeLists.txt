cmake_minimum_required(VERSION 3.22)
project(OurPaintConsumer LANGUAGES CXX)

include(CTest)
set(parent_testing "${BUILD_TESTING}")
set(CMAKE_DISABLE_FIND_PACKAGE_Qt6Test TRUE)
add_subdirectory(../.. OurPaintUI)

if(NOT "${BUILD_TESTING}" STREQUAL "${parent_testing}" OR TARGET ourpaint_ui_tests)
    message(FATAL_ERROR "The UI subdirectory changed the parent test configuration")
endif()

add_executable(ourpaint_consumer Main.cc)
target_link_libraries(ourpaint_consumer PRIVATE OurPaint::UI)
if(BUILD_TESTING)
    add_test(NAME parent_smoke COMMAND ourpaint_consumer)
    set_tests_properties(parent_smoke PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
