# Lab 0 — Project Skeleton & CMake Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Set up the cppagents repository skeleton with a working top-level CMake build, FetchContent-based GoogleTest integration, and a Lab 0 self-test that proves the infrastructure works.

**Architecture:** A top-level `CMakeLists.txt` orchestrates per-lab subdirectories. GoogleTest is fetched via FetchContent into the build tree (no system install required). Lab 0 contains a trivial `greet(name)` function with a gtest that verifies it — the test passing is the deliverable, proving the toolchain end-to-end works.

**Tech Stack:** CMake ≥ 3.20, C++20, GoogleTest (via FetchContent), Bash (for convenience script).

---

## File Structure

```
cppagents/
├── CMakeLists.txt              # NEW — top-level, sets C++20, includes labs
├── .gitignore                  # NEW
├── .env.example                # NEW
├── README.md                   # MODIFY — usage instructions
├── cmake/
│   └── FetchGoogleTest.cmake   # NEW — FetchContent helper
├── labs/
│   └── lab00_skeleton/
│       ├── README.md           # NEW — lab guide doc (Chinese)
│       ├── CMakeLists.txt      # NEW
│       ├── include/cppagents/lab00/
│       │   └── hello.hpp       # NEW — declares greet()
│       ├── src/
│       │   └── hello.cpp       # NEW — implements greet()
│       └── tests/
│           └── hello_test.cpp  # NEW — gtest self-test
└── scripts/
    └── run_all_tests.sh        # NEW — build + ctest convenience
```

**Responsibilities:**
- **Top-level `CMakeLists.txt`**: sets project metadata, C++20 standard, enables testing, conditionally includes lab subdirs based on `-DCPPAGENTS_LAB=...` (default = all).
- **`cmake/FetchGoogleTest.cmake`**: encapsulates GoogleTest FetchContent call, called once from top-level.
- **`labs/lab00_skeleton/CMakeLists.txt`**: builds `lab00_hello` library + `lab00_hello_test` executable, registers test with CTest.
- **`hello.hpp` / `hello.cpp`**: trivial `greet(std::string_view name) -> std::string` returning `"Hello, <name>!"`. The point is to give the test something to assert.
- **`hello_test.cpp`**: gtest verifying `greet` output — proves compile + link + test discovery + ctest registration all work.

---

## Task 1: Repository hygiene files

**Files:**
- Create: `.gitignore`
- Create: `.env.example`

- [ ] **Step 1.1: Create `.gitignore`**

Write `/Users/afourseven/GitSpace/cppagents/.gitignore`:

```gitignore
# Build artifacts
build/
build-*/
cmake-build-*/
out/

# CMake FetchContent staging
_deps/
third_party/

# Secrets
.env
.env.local

# IDE
.vscode/
.idea/
*.swp
.DS_Store

# Compiled binaries
*.o
*.a
*.so
*.dylib
*.exe
```

- [ ] **Step 1.2: Create `.env.example`**

Write `/Users/afourseven/GitSpace/cppagents/.env.example`:

```bash
# Copy to .env and fill in. Never commit .env.
# Get a key at https://platform.deepseek.com/
DEEPSEEK_API_KEY=
DEEPSEEK_BASE_URL=https://api.deepseek.com
```

- [ ] **Step 1.3: Commit**

```bash
git add .gitignore .env.example
git commit -m "chore: add gitignore and env template"
```

---

## Task 2: GoogleTest FetchContent helper

**Files:**
- Create: `cmake/FetchGoogleTest.cmake`

- [ ] **Step 2.1: Create the helper module**

Write `/Users/afourseven/GitSpace/cppagents/cmake/FetchGoogleTest.cmake`:

```cmake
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
```

- [ ] **Step 2.2: Commit**

```bash
git add cmake/FetchGoogleTest.cmake
git commit -m "build: add GoogleTest FetchContent helper"
```

---

## Task 3: Top-level CMakeLists.txt

**Files:**
- Create: `CMakeLists.txt`

- [ ] **Step 3.1: Write the top-level CMake file**

Write `/Users/afourseven/GitSpace/cppagents/CMakeLists.txt`:

```cmake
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

# Lab selection: -DCPPAGENTS_LAB=lab00 builds only that lab.
# Default (empty) builds all available labs.
set(CPPAGENTS_LAB "" CACHE STRING "Which lab to build (e.g. lab00). Empty = all.")

set(ALL_LABS lab00_skeleton)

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

foreach(lab ${LABS_TO_BUILD})
    add_subdirectory(labs/${lab})
endforeach()
```

- [ ] **Step 3.2: Verify configure step works (even without Lab 0 yet, will fail on add_subdirectory — that's expected; we'll fix in Task 4)**

Run:
```bash
cd /Users/afourseven/GitSpace/cppagents
cmake -B build -S .
```

Expected: configure fails with a message about `labs/lab00_skeleton/CMakeLists.txt` not existing. This proves the top-level file is being parsed correctly and FetchContent ran (you should see GoogleTest being downloaded into `build/_deps/`).

- [ ] **Step 3.3: Commit**

```bash
git add CMakeLists.txt
git commit -m "build: add top-level CMakeLists for C++20 + lab selection"
```

---

## Task 4: Lab 0 source — failing test first (TDD)

**Files:**
- Create: `labs/lab00_skeleton/tests/hello_test.cpp`
- Create: `labs/lab00_skeleton/CMakeLists.txt`
- Create: `labs/lab00_skeleton/include/cppagents/lab00/hello.hpp` (declaration only at this point)

- [ ] **Step 4.1: Write the test file FIRST**

Write `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/tests/hello_test.cpp`:

```cpp
#include <gtest/gtest.h>

#include "cppagents/lab00/hello.hpp"

TEST(Lab00Hello, GreetsByName) {
    EXPECT_EQ(cppagents::lab00::greet("World"), "Hello, World!");
}

TEST(Lab00Hello, GreetsEmptyName) {
    EXPECT_EQ(cppagents::lab00::greet(""), "Hello, !");
}

TEST(Lab00Hello, GreetsUnicodeName) {
    EXPECT_EQ(cppagents::lab00::greet("世界"), "Hello, 世界!");
}
```

- [ ] **Step 4.2: Write the header — declaration only, no definition**

Write `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/include/cppagents/lab00/hello.hpp`:

```cpp
#pragma once

#include <string>
#include <string_view>

namespace cppagents::lab00 {

// Returns "Hello, <name>!".
// Lab 0 sanity function — the simplest possible thing the test suite can verify.
std::string greet(std::string_view name);

}  // namespace cppagents::lab00
```

- [ ] **Step 4.3: Write the Lab 0 CMakeLists.txt**

Write `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/CMakeLists.txt`:

```cmake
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
```

- [ ] **Step 4.4: Verify the test fails to build (link error, no `greet` impl)**

Run:
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
cmake -B build -S . && cmake --build build
```

Expected: FAIL during link with an unresolved symbol error for `cppagents::lab00::greet`. This is the "RED" step of TDD — confirming the test exists and references the right symbol.

- [ ] **Step 4.5: Commit the failing red state (optional but useful for TDD discipline)**

```bash
git add labs/lab00_skeleton/
git commit -m "test(lab00): add hello_test (red — no impl yet)"
```

---

## Task 5: Implement `greet` and make tests pass

**Files:**
- Create: `labs/lab00_skeleton/src/hello.cpp`

- [ ] **Step 5.1: Write the implementation**

Write `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/src/hello.cpp`:

```cpp
#include "cppagents/lab00/hello.hpp"

namespace cppagents::lab00 {

std::string greet(std::string_view name) {
    std::string out;
    out.reserve(8 + name.size() + 1);
    out.append("Hello, ");
    out.append(name);
    out.append("!");
    return out;
}

}  // namespace cppagents::lab00
```

- [ ] **Step 5.2: Build**

Run:
```bash
cd /Users/afourseven/GitSpace/cppagents
cmake --build build
```

Expected: build succeeds; `build/labs/lab00_skeleton/lab00_hello_test` exists.

- [ ] **Step 5.3: Run the test**

Run:
```bash
ctest --test-dir build --output-on-failure
```

Expected output contains:
```
Test project .../cppagents/build
    Start 1: lab00_hello_test
1/1 Test #1: lab00_hello_test ..................   Passed
100% tests passed, 0 tests failed out of 1
```

- [ ] **Step 5.4: Commit**

```bash
git add labs/lab00_skeleton/src/hello.cpp
git commit -m "feat(lab00): implement greet() to make hello_test pass"
```

---

## Task 6: Lab 0 guide document (README)

**Files:**
- Create: `labs/lab00_skeleton/README.md`

- [ ] **Step 6.1: Write the lab guide (Chinese, per spec)**

Write `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/README.md`:

````markdown
# Lab 0 — 项目骨架与 CMake

## 学习目标

**C++ 学习点：**
- 无（本 lab 不写业务 C++，纯工具链）

**Agent 学习点：**
- 无（本 lab 是基础设施 lab）

**工具链学习点：**
- CMake ≥ 3.20 的基础语法（`project`、`add_library`、`add_executable`、`target_link_libraries`、`target_include_directories`）
- 使用 `FetchContent` 在配置阶段拉取第三方依赖（GoogleTest）
- 使用 CTest 注册测试并通过 `ctest` 运行
- 用 `-D` 选项做条件构建（`-DCPPAGENTS_LAB=lab00`）

## 背景知识

整个 cppagents 仓库是一个 lab 系列。每个 lab 是 `labs/labXX_*/` 下的一个独立子目录，
有自己的 `CMakeLists.txt`、`include/`、`src/`、`tests/`。顶层 `CMakeLists.txt`
通过 `add_subdirectory()` 把它们组织起来。

Lab 0 的唯一目标是：**证明工具链能跑通**。我们写一个最简单的函数 `greet(name)`，
配一个 gtest 单元测试，然后让 `ctest` 跑绿。

## 任务清单

按本 lab 实现计划（`docs/superpowers/plans/2026-05-20-lab00-skeleton.md`）执行。
关键产物：

1. `include/cppagents/lab00/hello.hpp` —— 声明 `greet`
2. `src/hello.cpp` —— 实现 `greet`
3. `tests/hello_test.cpp` —— 三个测试用例（普通字符串、空字符串、Unicode）
4. `CMakeLists.txt` —— 把上面拼起来

## C++ 新特性提示

本 lab 仅用到一个值得提一下的特性：

- **`std::string_view`**（C++17）：用作 `greet` 的参数类型。
  接受 `const std::string&`、`const char*`、字面量 `"World"` 都不需要构造临时对象。
  在 C++ 现代代码里，"只读字符串入参"几乎都应该用 `std::string_view`，避免无意义的拷贝。

  ```cpp
  std::string greet(std::string_view name);  // ✅
  std::string greet(const std::string& name);  // 过时
  std::string greet(std::string name);  // 拷贝，浪费
  ```

## 如何验证

```bash
# 从仓库根目录
cmake -B build -S .
cmake --build build
ctest --test-dir build --output-on-failure
```

只构建本 lab：

```bash
cmake -B build -S . -DCPPAGENTS_LAB=lab00
cmake --build build
ctest --test-dir build --output-on-failure
```

期望：1 个测试 (`lab00_hello_test`) 通过，含 3 个 case。

## 延伸阅读

- [CMake Tutorial](https://cmake.org/cmake/help/latest/guide/tutorial/index.html) —— 官方 step-by-step
- [FetchContent 文档](https://cmake.org/cmake/help/latest/module/FetchContent.html)
- [GoogleTest Primer](https://google.github.io/googletest/primer.html)
- [cppreference: `std::string_view`](https://en.cppreference.com/w/cpp/string/basic_string_view)

## 毕业到 common/

本 lab 没有需要毕业到 `common/` 的产物 —— `greet` 仅用于自检，后续 lab 不会复用。
````

- [ ] **Step 6.2: Commit**

```bash
git add labs/lab00_skeleton/README.md
git commit -m "docs(lab00): add lab guide README"
```

---

## Task 7: Convenience script `scripts/run_all_tests.sh`

**Files:**
- Create: `scripts/run_all_tests.sh`

- [ ] **Step 7.1: Write the script**

Write `/Users/afourseven/GitSpace/cppagents/scripts/run_all_tests.sh`:

```bash
#!/usr/bin/env bash
# Build all labs and run their tests.
#
# Usage:
#   scripts/run_all_tests.sh              # all labs
#   scripts/run_all_tests.sh lab00        # only lab00
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

LAB="${1:-}"
BUILD_DIR="build"

if [[ -n "$LAB" ]]; then
    cmake -B "$BUILD_DIR" -S . -DCPPAGENTS_LAB="$LAB"
else
    cmake -B "$BUILD_DIR" -S .
fi

cmake --build "$BUILD_DIR" --parallel
ctest --test-dir "$BUILD_DIR" --output-on-failure
```

- [ ] **Step 7.2: Make it executable**

Run:
```bash
chmod +x /Users/afourseven/GitSpace/cppagents/scripts/run_all_tests.sh
```

- [ ] **Step 7.3: Verify it works end-to-end from a clean build**

Run:
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
./scripts/run_all_tests.sh
```

Expected: configure → build → test all succeed; final line shows `100% tests passed, 0 tests failed out of 1`.

- [ ] **Step 7.4: Commit**

```bash
git add scripts/run_all_tests.sh
git commit -m "chore: add run_all_tests.sh convenience script"
```

---

## Task 8: Update top-level README

**Files:**
- Modify: `README.md`

- [ ] **Step 8.1: Read current README**

Run:
```bash
cat /Users/afourseven/GitSpace/cppagents/README.md
```

Note the current content (likely just a title from initial commit).

- [ ] **Step 8.2: Replace with full README**

Write `/Users/afourseven/GitSpace/cppagents/README.md`:

````markdown
# cppagents

渐进式 lab 形式的 C++20 项目，目标是同时学习现代 agent 流程和现代 C++ 语法。

完整设计见 [`docs/superpowers/specs/2026-05-20-cppagents-design.md`](docs/superpowers/specs/2026-05-20-cppagents-design.md)。

## 快速开始

```bash
# 构建所有 lab 并跑测试
./scripts/run_all_tests.sh

# 或者手动
cmake -B build -S .
cmake --build build
ctest --test-dir build --output-on-failure
```

只构建某一个 lab：

```bash
./scripts/run_all_tests.sh lab00
# 等价于
cmake -B build -S . -DCPPAGENTS_LAB=lab00
```

## Lab 索引

| Lab | 主题 | 状态 |
|---|---|---|
| [Lab 0](labs/lab00_skeleton/README.md) | 项目骨架与 CMake | ✅ |

## 环境要求

- CMake ≥ 3.20
- C++20 编译器（clang ≥ 15 / gcc ≥ 12 / Apple clang 15+）
- Git（用于 FetchContent 拉取 GoogleTest）
- 网络（首次配置时下载 GoogleTest）

## API Key

后续 lab 需要 DeepSeek API：

```bash
cp .env.example .env
# 编辑 .env 填入 DEEPSEEK_API_KEY
```

`.env` 不会被提交。
````

- [ ] **Step 8.3: Verify final state of repo**

Run:
```bash
cd /Users/afourseven/GitSpace/cppagents
git status
```

Expected: only `README.md` is modified.

- [ ] **Step 8.4: Final test run before commit**

Run:
```bash
./scripts/run_all_tests.sh
```

Expected: all green.

- [ ] **Step 8.5: Commit**

```bash
git add README.md
git commit -m "docs: rewrite README with build instructions and lab index"
```

---

## Acceptance Criteria (Lab 0 Complete)

- [ ] `cmake -B build -S .` configures cleanly (downloads GoogleTest via FetchContent)
- [ ] `cmake --build build` builds with zero warnings on clang/gcc
- [ ] `ctest --test-dir build --output-on-failure` reports `100% tests passed, 0 tests failed out of 1` (the one test being `lab00_hello_test`, which itself contains 3 cases)
- [ ] `./scripts/run_all_tests.sh lab00` works as a shortcut
- [ ] Git log shows ~8 small, well-scoped commits
- [ ] `labs/lab00_skeleton/README.md` exists with the 6 standard sections (学习目标 / 背景知识 / 任务清单 / C++ 新特性提示 / 如何验证 / 延伸阅读)

When all the above pass, Lab 0 is done and we can move on to writing the Lab 1 implementation plan.
