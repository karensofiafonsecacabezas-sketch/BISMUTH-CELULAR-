cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

# El nombre del proyecto DEBE coincidir con el "id" de mod.json.
# Geode busca el binario como "<id>.<plataforma>.so" (p.ej. bismuth.panel.android64.so).
# Si aqui se usa otro nombre, el launcher informa:
#   "Unable to find platform binary under the name \"bismuth.panel.android64.so\""
set(MOD_ID "bismuth.panel")
project(${MOD_ID} VERSION 1.5.0)

# Add all source files inside src (recursively)
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)

# Set up the mod binary
add_library(${MOD_ID} SHARED ${SOURCES})
set_target_properties(${MOD_ID} PROPERTIES OUTPUT_NAME "${MOD_ID}")

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
    message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

# Set up dependencies, resources, and link Geode.
setup_geode_mod(${MOD_ID})