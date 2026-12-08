cmake_minimum_required(VERSION 3.25)

project(HomeAutomation LANGUAGES CXX)

include(CTest)

# These cache controls let CMake presets select instrumentation without global compiler flags.
set(HA_SANITIZER "none" CACHE STRING "Sanitizer mode selected by the CMake preset")
set_property(CACHE HA_SANITIZER PROPERTY STRINGS none address-undefined thread)
option(HA_ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

add_library(project_warnings INTERFACE)
target_compile_options(project_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
    -Werror
)

add_library(project_coverage INTERFACE)
if(HA_ENABLE_COVERAGE)
    target_compile_options(project_coverage INTERFACE --coverage -O0 -g)
    target_link_options(project_coverage INTERFACE --coverage)
endif()

add_library(project_sanitizers INTERFACE)
if(HA_SANITIZER STREQUAL "address-undefined")
    target_compile_options(project_sanitizers INTERFACE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )
    target_link_options(project_sanitizers INTERFACE -fsanitize=address,undefined)
elseif(HA_SANITIZER STREQUAL "thread")
    target_compile_options(project_sanitizers INTERFACE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(project_sanitizers INTERFACE -fsanitize=thread)
elseif(NOT HA_SANITIZER STREQUAL "none")
    message(FATAL_ERROR "Unsupported HA_SANITIZER value: ${HA_SANITIZER}")
endif()

add_subdirectory(src/domain)
add_subdirectory(src/application)
add_subdirectory(src/infrastructure)

if(BUILD_TESTING)
    find_package(GTest REQUIRED CONFIG)
    add_subdirectory(tests)
endif()
