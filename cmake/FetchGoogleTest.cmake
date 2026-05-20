# Pulls GoogleTest at configure time via FetchContent.
# Pinned to a known release tag for reproducibility.

include(FetchContent)

set(GTEST_VERSION v1.14.0)

# Prevent GoogleTest from overriding our compiler/linker options on Windows.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

# Don't install GoogleTest when running `cmake --install`.
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG ${GTEST_VERSION}
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(googletest)

# Convenience: a CMake function labs can use to register a gtest binary.
# Usage: cppagents_add_gtest(target_name SOURCES file.cpp LINKS lib_under_test)
function(cppagents_add_gtest target)
    cmake_parse_arguments(ARG "" "" "SOURCES;LINKS" ${ARGN})
    add_executable(${target} ${ARG_SOURCES})
    target_link_libraries(${target} PRIVATE GTest::gtest_main ${ARG_LINKS})
    target_compile_features(${target} PRIVATE cxx_std_20)
    add_test(NAME ${target} COMMAND ${target})
endfunction()