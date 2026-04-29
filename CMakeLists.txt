cmake_minimum_required(VERSION 3.10...3.28)

project(minimal_chord_extrc_max NONE)

# Self-contained source tree vendored inside this folder.
set(
    CHORD_EXTRC_SOURCE_DIR
    "${CMAKE_CURRENT_LIST_DIR}/chord_extrc_src"
    CACHE PATH
    "Path to local chord_extrc source tree"
)

# Convenience variable: pass -DLIBTORCH_DIR=/path/to/libtorch
if(DEFINED LIBTORCH_DIR AND NOT DEFINED CMAKE_PREFIX_PATH)
    set(CMAKE_PREFIX_PATH "${LIBTORCH_DIR}" CACHE STRING "Torch prefix path" FORCE)
endif()

if(NOT EXISTS "${CHORD_EXTRC_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Cannot find source CMakeLists at: ${CHORD_EXTRC_SOURCE_DIR}")
endif()

message(STATUS "Using chord extractor source: ${CHORD_EXTRC_SOURCE_DIR}")
message(STATUS "Using CMAKE_PREFIX_PATH: ${CMAKE_PREFIX_PATH}")

# Reuse the existing project without duplicating build logic.
add_subdirectory("${CHORD_EXTRC_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/chord_extrc_build")
