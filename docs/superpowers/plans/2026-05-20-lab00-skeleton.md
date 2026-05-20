# Lab 0 —— 项目骨架与 CMake 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**目标：** 搭起 cppagents 仓库骨架——顶层 CMake、通过 FetchContent 接入 GoogleTest、一个 Lab 0 自检测试跑绿，证明工具链端到端可用。

**架构：** 顶层 `CMakeLists.txt` 通过 `add_subdirectory` 组织各个 lab 子目录。GoogleTest 用 FetchContent 在配置阶段拉到 build 目录里，无需系统安装。Lab 0 实现一个最简单的 `greet(name)` 函数 + 一个 gtest，**测试跑绿本身就是交付物**。

**技术栈：** CMake ≥ 3.20、C++20、GoogleTest（FetchContent）、Bash（便捷脚本）。

---

## 文件结构

```
cppagents/
├── CMakeLists.txt              # 新增 —— 顶层，设置 C++20，include 各 lab
├── .gitignore                  # 新增
├── .env.example                # 新增
├── README.md                   # 修改 —— 加上使用说明
├── cmake/
│   └── FetchGoogleTest.cmake   # 新增 —— FetchContent helper
├── labs/
│   └── lab00_skeleton/
│       ├── README.md           # 新增 —— lab 引导文档（中文）
│       ├── CMakeLists.txt      # 新增
│       ├── include/cppagents/lab00/
│       │   └── hello.hpp       # 新增 —— greet() 声明
│       ├── src/
│       │   └── hello.cpp       # 新增 —— greet() 实现
│       └── tests/
│           └── hello_test.cpp  # 新增 —— gtest 自检
└── scripts/
    └── run_all_tests.sh        # 新增 —— build + ctest 一键脚本
```

**各文件职责：**
- **顶层 `CMakeLists.txt`**：设置工程元信息、C++20 标准、启用测试、按 `-DCPPAGENTS_LAB=...` 条件 include lab 子目录（默认全部）。
- **`cmake/FetchGoogleTest.cmake`**：封装 GoogleTest 的 FetchContent 调用，被顶层 include 一次。
- **`labs/lab00_skeleton/CMakeLists.txt`**：构建 `lab00_hello` 库 + `lab00_hello_test` 可执行文件，注册到 CTest。
- **`hello.hpp` / `hello.cpp`**：极简 `greet(std::string_view name) -> std::string`，返回 `"Hello, <name>!"`，只为给测试一个能断言的对象。
- **`hello_test.cpp`**：gtest 验证 `greet` 输出，证明编译 + 链接 + 测试发现 + ctest 注册全链路通。

---

## Task 1：仓库基础卫生

**Files:**
- Create: `.gitignore`
- Create: `.env.example`

- [ ] **Step 1.1：写 `.gitignore`**

写入 `/Users/afourseven/GitSpace/cppagents/.gitignore`：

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

- [ ] **Step 1.2：写 `.env.example`**

写入 `/Users/afourseven/GitSpace/cppagents/.env.example`：

```bash
# Copy to .env and fill in. Never commit .env.
# Get a key at https://platform.deepseek.com/
DEEPSEEK_API_KEY=
DEEPSEEK_BASE_URL=https://api.deepseek.com
```

- [ ] **Step 1.3：提交**

```bash
git add .gitignore .env.example
git commit -m "chore: add gitignore and env template"
```

---

## Task 2：GoogleTest FetchContent helper

**Files:**
- Create: `cmake/FetchGoogleTest.cmake`

- [ ] **Step 2.1：创建 helper 模块**

写入 `/Users/afourseven/GitSpace/cppagents/cmake/FetchGoogleTest.cmake`：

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

- [ ] **Step 2.2：提交**

```bash
git add cmake/FetchGoogleTest.cmake
git commit -m "build: add GoogleTest FetchContent helper"
```

---

## Task 3：顶层 CMakeLists.txt

**Files:**
- Create: `CMakeLists.txt`

- [ ] **Step 3.1：写顶层 CMake 文件**

写入 `/Users/afourseven/GitSpace/cppagents/CMakeLists.txt`：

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

- [ ] **Step 3.2：验证 configure 阶段**（此时 Lab 0 还没建，预期会在 add_subdirectory 处失败——这是正常的，Task 4 会补上）

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
cmake -B build -S .
```

期望：configure 失败，提示 `labs/lab00_skeleton/CMakeLists.txt` 不存在。但在失败之前你应该看到 GoogleTest 被下载到 `build/_deps/`，这证明顶层文件解析正确、FetchContent 已经跑过了。

- [ ] **Step 3.3：提交**

```bash
git add CMakeLists.txt
git commit -m "build: add top-level CMakeLists for C++20 + lab selection"
```

---

## Task 4：Lab 0 源码 —— 先写测试（TDD 红）

**Files:**
- Create: `labs/lab00_skeleton/tests/hello_test.cpp`
- Create: `labs/lab00_skeleton/CMakeLists.txt`
- Create: `labs/lab00_skeleton/include/cppagents/lab00/hello.hpp` （此阶段只声明）

- [ ] **Step 4.1：先写测试文件**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/tests/hello_test.cpp`：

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

- [ ] **Step 4.2：写头文件 —— 只声明，不实现**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/include/cppagents/lab00/hello.hpp`：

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

- [ ] **Step 4.3：写 Lab 0 的 CMakeLists.txt**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/CMakeLists.txt`：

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

- [ ] **Step 4.4：验证测试在链接阶段失败**（因为 `greet` 还没实现）

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
cmake -B build -S . && cmake --build build
```

期望：链接失败，提示 `cppagents::lab00::greet` undefined。这就是 TDD 的"红"状态——证明测试存在并且引用了正确的符号。

- [ ] **Step 4.5：提交红状态**（TDD 习惯，可选但推荐）

```bash
git add labs/lab00_skeleton/
git commit -m "test(lab00): add hello_test (red — no impl yet)"
```

---

## Task 5：实现 `greet`，让测试变绿

**Files:**
- Create: `labs/lab00_skeleton/src/hello.cpp`

- [ ] **Step 5.1：写实现**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/src/hello.cpp`：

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

- [ ] **Step 5.2：构建**

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
cmake --build build
```

期望：构建成功，`build/labs/lab00_skeleton/lab00_hello_test` 文件存在。

- [ ] **Step 5.3：运行测试**

执行：
```bash
ctest --test-dir build --output-on-failure
```

期望输出包含：
```
Test project .../cppagents/build
    Start 1: lab00_hello_test
1/1 Test #1: lab00_hello_test ..................   Passed
100% tests passed, 0 tests failed out of 1
```

- [ ] **Step 5.4：提交**

```bash
git add labs/lab00_skeleton/src/hello.cpp
git commit -m "feat(lab00): implement greet() to make hello_test pass"
```

---

## Task 6：Lab 0 引导文档（README）

**Files:**
- Create: `labs/lab00_skeleton/README.md`

- [ ] **Step 6.1：写 lab 引导文档（中文，遵循 spec 约定）**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab00_skeleton/README.md`：

````markdown
# Lab 0 —— 项目骨架与 CMake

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

- [ ] **Step 6.2：提交**

```bash
git add labs/lab00_skeleton/README.md
git commit -m "docs(lab00): add lab guide README"
```

---

## Task 7：便捷脚本 `scripts/run_all_tests.sh`

**Files:**
- Create: `scripts/run_all_tests.sh`

- [ ] **Step 7.1：写脚本**

写入 `/Users/afourseven/GitSpace/cppagents/scripts/run_all_tests.sh`：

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

- [ ] **Step 7.2：加可执行权限**

执行：
```bash
chmod +x /Users/afourseven/GitSpace/cppagents/scripts/run_all_tests.sh
```

- [ ] **Step 7.3：从干净状态端到端验证**

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
./scripts/run_all_tests.sh
```

期望：configure → build → test 全成功，最后一行 `100% tests passed, 0 tests failed out of 1`。

- [ ] **Step 7.4：提交**

```bash
git add scripts/run_all_tests.sh
git commit -m "chore: add run_all_tests.sh convenience script"
```

---

## Task 8：更新顶层 README

**Files:**
- Modify: `README.md`

- [ ] **Step 8.1：查看现有 README**

执行：
```bash
cat /Users/afourseven/GitSpace/cppagents/README.md
```

记一下当前内容（很可能只是初始 commit 留下的标题）。

- [ ] **Step 8.2：替换成完整 README**

写入 `/Users/afourseven/GitSpace/cppagents/README.md`：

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

- [ ] **Step 8.3：检查仓库状态**

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
git status
```

期望：只有 `README.md` 被修改。

- [ ] **Step 8.4：提交前最后跑一次完整测试**

执行：
```bash
./scripts/run_all_tests.sh
```

期望：全绿。

- [ ] **Step 8.5：提交**

```bash
git add README.md
git commit -m "docs: rewrite README with build instructions and lab index"
```

---

## 验收标准（Lab 0 完成的判定）

- [ ] `cmake -B build -S .` 干净 configure 成功（首次会下载 GoogleTest）
- [ ] `cmake --build build` 在 clang / gcc 下零警告通过
- [ ] `ctest --test-dir build --output-on-failure` 显示 `100% tests passed, 0 tests failed out of 1`（这 1 个测试是 `lab00_hello_test`，内含 3 个 case）
- [ ] `./scripts/run_all_tests.sh lab00` 可作快捷方式工作
- [ ] git log 大约 8 个小而聚焦的 commit
- [ ] `labs/lab00_skeleton/README.md` 存在，包含 6 个标准段落（学习目标 / 背景知识 / 任务清单 / C++ 新特性提示 / 如何验证 / 延伸阅读）

以上全过之后，Lab 0 完成，接下来可以写 Lab 1（消息类型与 `std::variant`）的实现计划。
