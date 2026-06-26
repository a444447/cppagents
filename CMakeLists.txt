cmake_minimum_required(VERSION 3.20)

project(cppagents
    VERSION 0.1.0
    DESCRIPTION "Lab-style learning project for modern agents in C++20"
    LANGUAGES CXX
)

# Global C++ settings
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compile commands for clangd / IDE tooling
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default to Debug if not specified (learning project)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Enable warnings on the main toolchains
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Shared CMake modules
list(APPEND CMAKE_MODULE_PATH ${CMAKE_SOURCE_DIR}/cmake)

# Testing infrastructure (must come before adding lab subdirs)
enable_testing()
include(FetchGoogleTest)
include(FetchJson)

# Lab selection: -DCPPAGENTS_LAB=lab00 builds only that lab.
# Default (empty) builds all available labs.
set(CPPAGENTS_LAB "" CACHE STRING "Which lab to build (e.g. lab00). Empty = all.")

set(ALL_LABS lab00_skeleton lab01_message_variant lab02_chat_envelope lab03_http_client lab04_tools)



if(CPPAGENTS_LAB STREQUAL "")
    set(LABS_TO_BUILD ${ALL_LABS})
else()
    # Allow short form: lab00 -> lab00_skeleton
    set(LABS_TO_BUILD "")
    foreach(lab ${ALL_LABS})
        if(lab MATCHES "^${CPPAGENTS_LAB}")
            list(APPEND LABS_TO_BUILD ${lab})
        endif()
    endforeach()
    if(LABS_TO_BUILD STREQUAL "")
        message(FATAL_ERROR "Unknown lab '${CPPAGENTS_LAB}'. Available: ${ALL_LABS}")
    endif()
endif()

message(STATUS "Building labs: ${LABS_TO_BUILD}")

add_subdirectory(common)

foreach(lab ${LABS_TO_BUILD})
    add_subdirectory(labs/${lab})
endforeach()