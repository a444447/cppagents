# Lab 0 — Project Skeleton & CMake
#
# Builds a tiny library + gtest binary. The point is to prove the
# toolchain (CMake + FetchContent + GoogleTest + CTest) works end-to-end.

add_library(lab00_hello
    src/hello.cpp
)

target_include_directories(lab00_hello PUBLIC include)
target_compile_features(lab00_hello PUBLIC cxx_std_20)

cppagents_add_gtest(lab00_hello_test
    SOURCES tests/hello_test.cpp
    LINKS lab00_hello
)