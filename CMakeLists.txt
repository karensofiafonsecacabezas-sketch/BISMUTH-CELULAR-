cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(BismuthPanel VERSION 1.0.0)

add_library(${PROJECT_NAME} SHARED
    src/entry.cpp
    src/core.cpp
    src/popup.cpp
    src/bot.cpp
    src/perf_particles.cpp
    src/perf_death.cpp
    src/perf_ldm.cpp
    src/perf_shake.cpp
    src/perf_trail.cpp
    src/level_confirm.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})