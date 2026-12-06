cmake_minimum_required(VERSION 3.16)
project(OurPaint)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory(Lib)
add_subdirectory(App)

option(BUILD_LIB_TESTS "Build Lib tests" ON)

if(BUILD_LIB_TESTS)
    enable_testing()
    add_subdirectory(Lib/Tests)
endif()