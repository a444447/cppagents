# Lab 0 —— 项目骨架与 CMake

本 lab 是基础设施 lab，目标是**让工具链端到端跑通**。我们写一个最简单的 `greet(name)` 函数 + 一个 gtest 单元测试，证明 CMake、FetchContent、GoogleTest、CTest 全链路 OK。后续每个 lab 都基于这套骨架展开。

---

## 学习目标

**工具链：**
- CMake ≥ 3.20 的基础语法
- 用 `FetchContent` 在配置阶段拉第三方依赖（GoogleTest）
- 用 CTest 注册测试并通过 `ctest` 命令运行
- 通过 `-DCPPAGENTS_LAB=labXX` 做条件构建

**C++：**
- `std::string_view`（C++17）作为只读字符串入参的现代写法
- 命名空间嵌套语法 `namespace a::b { ... }`（C++17）

**gtest：**
- 用 `TEST(SuiteName, CaseName)` 写最基础的单元测试
- `EXPECT_EQ` 与 `ASSERT_EQ` 的区别
- `gtest_main` 自动提供 `main`，无需自己写

---

## 背景知识

### 仓库组织

整个项目按 lab 分层：

```
labs/labXX_*/
├── README.md          # 本 lab 的引导文档（你正在看的就是 Lab 0 的）
├── CMakeLists.txt     # 本 lab 的构建脚本
├── include/cppagents/labXX/  # 公开头文件
├── src/               # 实现
└── tests/             # gtest 测试
```

顶层 `CMakeLists.txt` 把所有 lab `add_subdirectory()` 进来。可以用 `-DCPPAGENTS_LAB=lab00` 只构建某一个 lab。

### CMake `FetchContent` 概念

老办法是先在系统装好 GoogleTest 再 `find_package(GTest)`，每个机器都要配。`FetchContent` 让 CMake 在配置阶段从 GitHub 拉源码到 `build/_deps/`，作为子项目一起编。优点：

- 零环境依赖，clone 仓库即可构建
- 版本固定可复现（我们 pin 到 `v1.14.0`）

代价：第一次 configure 会慢一点（要下载）。

### 为什么 Lab 0 写得这么简单

`greet` 函数本身没有任何学习价值——它存在的唯一意义是**给测试一个能断言的对象**。能让 `ctest` 跑出 `100% tests passed` 才是这一关的交付物。

---

## 任务清单

按 [`docs/superpowers/plans/2026-05-20-lab00-skeleton.md`](../../docs/superpowers/plans/2026-05-20-lab00-skeleton.md) 执行。关键产物：

| 文件 | 责任 |
|---|---|
| `include/cppagents/lab00/hello.hpp` | 声明 `greet(std::string_view) -> std::string` |
| `src/hello.cpp` | 实现 |
| `tests/hello_test.cpp` | 三个测试用例：普通字符串、空字符串、Unicode |
| `CMakeLists.txt` | 把库和测试拼起来，注册到 CTest |

---

## C++ 新特性提示

### 1. `std::string_view`（C++17）—— 只读字符串入参的现代写法

```cpp
#include <string_view>

// ✅ 现代写法
std::string greet(std::string_view name);

// ❌ 过时（C++03 风格）：每次传字面量要构造一次 std::string
std::string greet(const std::string& name);

// ❌ 浪费：值传递会无意义拷贝
std::string greet(std::string name);
```

**关键点：**

- `string_view` 是一个**非拥有视图**——内部就是 `(const char* ptr, size_t len)` 两个指针字段，传参近乎零开销。
- 它能从 `std::string`、`const char*`、字面量 `"hello"` 隐式构造，所以调用方写起来一样自然。
- **不要保存 `string_view` 成员变量**指向的字符串可能在它之后被销毁，造成悬垂引用。它适合做函数入参，不适合做对象状态。
- 它没有 `c_str()`，因为可能不是 null-terminated。如果你要传给 C API，先 `std::string(sv).c_str()`。

cppreference：<https://en.cppreference.com/w/cpp/string/basic_string_view>

### 2. 嵌套命名空间语法（C++17）

```cpp
// ✅ C++17：一行搞定
namespace cppagents::lab00 {
    std::string greet(std::string_view name);
}

// ❌ 旧写法：缩进套娃
namespace cppagents {
    namespace lab00 {
        std::string greet(std::string_view name);
    }
}
```

整个仓库后续每个 lab 都会用 `cppagents::labXX` 这种嵌套命名空间，记一下这种写法。

### 3. 字符串拼接的小细节

`hello.cpp` 实现里有这一行：

```cpp
out.reserve(8 + name.size() + 1);
```

`reserve` 提前分配好容量，避免后续多次 `append` 时反复扩容（每次扩容是 realloc + copy）。对一次性返回的字符串而言这是微优化，但形成习惯有好处——你以后在音视频里处理 buffer 拼装时同样的思路。

---

## gtest 用法提示

### 最基础的测试结构

```cpp
#include <gtest/gtest.h>

TEST(SuiteName, CaseName) {
    EXPECT_EQ(actual, expected);
}
```

- `SuiteName` 是测试套件名（一组相关测试共享一个名字），`CaseName` 是单个测试名。Lab 0 里我们用 `Lab00Hello` 作为套件。
- gtest 会自动收集所有 `TEST` 宏生成的测试，运行时按 `SuiteName.CaseName` 输出。

### `EXPECT_*` vs `ASSERT_*`

| 宏家族 | 失败时行为 |
|---|---|
| `EXPECT_EQ(a, b)` 等 | 标记测试失败，但**继续执行后面的断言** |
| `ASSERT_EQ(a, b)` 等 | 标记测试失败并**立即从当前测试函数 return** |

**经验法则：** 默认用 `EXPECT_*`（一次能看到更多失败信息）；只有"后面的断言依赖前面成立才有意义"时（比如检查指针非空之后才能解引用）才用 `ASSERT_*`。

### 常用断言一览

```cpp
EXPECT_EQ(a, b);      // a == b
EXPECT_NE(a, b);      // a != b
EXPECT_LT/LE/GT/GE    // < <= > >=
EXPECT_TRUE(cond);
EXPECT_FALSE(cond);
EXPECT_THROW(stmt, ExceptionType);
EXPECT_NO_THROW(stmt);
EXPECT_NEAR(a, b, eps);  // 浮点
```

### `gtest_main`

注意我们的 `CMakeLists.txt` 链接的是 `GTest::gtest_main` 而不是 `GTest::gtest`：

```cmake
target_link_libraries(${target} PRIVATE GTest::gtest_main ${ARG_LINKS})
```

`gtest_main` 帮你提供了 `main` 函数，里面调用 `RUN_ALL_TESTS()`。你写测试文件时**不要自己写 main**，否则会重定义。

如果将来某个 lab 需要自定义 `main`（比如初始化全局状态），那时再切到 `GTest::gtest` 并自己写 main。Lab 0 不需要。

### Lab 0 测试解读

```cpp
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

三个用例覆盖了：正常值、边界值（空串）、Unicode（确认源文件 UTF-8 + 字符串 byte 级 append 是透明的——`std::string` 本质就是字节序列）。

---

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

或者用便捷脚本：

```bash
./scripts/run_all_tests.sh lab00
```

**期望输出：**

```
Test project .../cppagents/build
    Start 1: lab00_hello_test
1/1 Test #1: lab00_hello_test ..................   Passed
100% tests passed, 0 tests failed out of 1
```

注意 ctest 看到的是"1 个测试"，因为它以**可执行文件**为单位；可执行文件内部有 3 个 case。想看每个 case 的输出可以直接跑二进制：

```bash
./build/labs/lab00_skeleton/lab00_hello_test
```

会看到类似：

```
[==========] Running 3 tests from 1 test suite.
[----------] 3 tests from Lab00Hello
[ RUN      ] Lab00Hello.GreetsByName
[       OK ] Lab00Hello.GreetsByName (0 ms)
...
[  PASSED  ] 3 tests.
```

---

## 延伸阅读

- [CMake Tutorial（官方）](https://cmake.org/cmake/help/latest/guide/tutorial/index.html)
- [`FetchContent` 文档](https://cmake.org/cmake/help/latest/module/FetchContent.html)
- [GoogleTest Primer](https://google.github.io/googletest/primer.html) —— gtest 入门必读
- [GoogleTest Assertions Reference](https://google.github.io/googletest/reference/assertions.html) —— 所有断言宏的完整列表
- [cppreference: `std::string_view`](https://en.cppreference.com/w/cpp/string/basic_string_view)
- [C++17 nested namespaces](https://en.cppreference.com/w/cpp/language/namespace#Nested_namespaces)

---

## 毕业到 `common/`

本 lab 没有需要毕业到 `common/` 的产物 —— `greet` 仅用于自检，后续 lab 不会复用。

**下一站：** Lab 1 —— 消息类型与 `std::variant`。
