cmake_minimum_required(VERSION 3.25)

project(ew101_radar_simulation_core
    VERSION 0.2.0
    DESCRIPTION "EW 101 Radar and Electronic Warfare Link Budget Engine"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EW101_BUILD_TESTS "Build GoogleTest unit test suite" ON)

add_library(ew101_warnings INTERFACE)
if(MSVC)
    target_compile_options(ew101_warnings INTERFACE
        /W4
        /WX
        /permissive-
    )
else()
    target_compile_options(ew101_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wconversion
        -Wsign-conversion
    )
endif()

add_library(ew101_core STATIC
    src/ElectronicWarfare.cpp
)
add_library(ew101::core ALIAS ew101_core)

target_include_directories(ew101_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(ew101_core PUBLIC cxx_std_17)
target_link_libraries(ew101_core PRIVATE ew101_warnings)

add_executable(simulate_engagement
    apps/simulate_engagement.cpp
)
target_link_libraries(simulate_engagement PRIVATE
    ew101::core
    ew101_warnings
)

if(EW101_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
