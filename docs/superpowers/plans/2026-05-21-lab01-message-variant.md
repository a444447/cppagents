# Lab 1 —— 消息类型与 std::variant 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**目标：** 用 `std::variant` 建立 agent 的核心领域模型——四种角色的消息（system / user / assistant / tool），并用 nlohmann/json 实现单条消息的 `to_json` / `from_json` 序列化，做到 JSON round-trip 无损。

**架构：** 每种角色是一个独立的 struct（`SystemMessage` / `UserMessage` / `AssistantMessage` / `ToolMessage`），`Message = std::variant<...>` 把它们统一成一个类型。`AssistantMessage` 内嵌可选文本和 `ToolCall` 列表。领域类型（`message.hpp`）与序列化层（`message_json.hpp`）分成两个头文件，保持关注点分离——只想用消息类型的代码不必拖进 nlohmann/json 依赖。

**技术栈：** C++20、`std::variant` / `std::optional`、nlohmann/json（FetchContent，本 lab 首次引入）、GoogleTest。

---

## 设计说明：消息模型

对齐 OpenAI / DeepSeek 的 chat completion 消息格式：

| 角色 | JSON 形态 |
|---|---|
| system | `{"role":"system","content":"..."}` |
| user | `{"role":"user","content":"..."}` |
| assistant（纯文本） | `{"role":"assistant","content":"..."}` |
| assistant（带工具调用） | `{"role":"assistant","content":null,"tool_calls":[...]}` |
| tool | `{"role":"tool","content":"...","tool_call_id":"call_x"}` |

`tool_calls` 里每个元素：

```json
{"id":"call_x","type":"function","function":{"name":"get_time","arguments":"{}"}}
```

注意 `arguments` 是一个**被 JSON 编码进字符串的对象**（字符串里又是一段 JSON），这是 OpenAI 协议的设计，本 lab 我们原样存成 `std::string`，不解析它——参数解析留到 Lab 4。

---

## 文件结构

```
cppagents/
├── CMakeLists.txt                       # 修改 —— include FetchJson，ALL_LABS 加 lab01
├── README.md                            # 修改 —— lab 索引加一行
├── cmake/
│   └── FetchJson.cmake                  # 新增 —— nlohmann/json FetchContent helper
└── labs/
    └── lab01_message_variant/
        ├── README.md                    # 新增 —— lab 引导文档（中文）
        ├── CMakeLists.txt               # 新增
        ├── include/cppagents/lab01/
        │   ├── message.hpp              # 新增 —— 领域类型：四种 struct + Message + Role
        │   ├── overload.hpp             # 新增 —— std::visit 的 overload 模式 helper
        │   └── message_json.hpp         # 新增 —— to_json / from_json 声明
        ├── src/
        │   ├── message.cpp              # 新增 —— role() / to_string(Role)
        │   └── message_json.cpp         # 新增 —— 全部 to_json / from_json
        └── tests/
            ├── message_test.cpp         # 新增 —— 构造 / role / visit / 相等性
            └── message_json_test.cpp    # 新增 —— JSON 序列化 round-trip
```

**各文件职责：**
- **`message.hpp`**：纯领域类型，零序列化依赖。定义四个消息 struct、`ToolCall`、`Message` variant、`Role` enum、`role()` 与 `to_string(Role)` 声明。
- **`overload.hpp`**：`overload` 模板 + 推导指引，把多个 lambda 打包成一个 visitor。
- **`message_json.hpp`**：所有 `to_json` / `from_json` 自由函数声明，依赖 nlohmann/json。
- **`message.cpp`**：`role()`（用 `std::visit` + overload 实现）、`to_string(Role)`。
- **`message_json.cpp`**：所有序列化函数定义。
- **`tests/`**：验证标尺，**学习者不修改**。

---

## Task 1：Lab 1 引导文档

**Files:**
- Create: `labs/lab01_message_variant/README.md`

> 引导文档先行——做后续 task 时手边就有完整 guide 可查。

- [ ] **Step 1.1：写引导文档**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/README.md`：

````markdown
# Lab 1 —— 消息类型与 std::variant

本 lab 建立整个 agent 的**核心领域模型**：消息（Message）。一次 LLM 对话本质上就是一个消息列表，所以把这个类型设计好，后面所有 lab 都受益。同时这是你第一次正式用 `std::variant` 表达"和类型 / sum type"。

---

## 学习目标

**C++：**
- 用 `std::variant` 表达"几选一"的类型（sum type）
- 用 `std::visit` + overload 模式对 variant 做类型分发
- 用 `std::optional` 表达"可能没有"的字段
- `enum class`（强类型枚举）
- C++20 designated initializers（指定初始化器）
- C++20 defaulted `operator==`（默认比较运算符）
- 结构化绑定（structured bindings）拆解 struct

**Agent：**
- chat completion 的四种消息角色（system / user / assistant / tool）
- `tool_call` 是 assistant 消息的一部分，不是独立角色
- `tool` 角色消息如何用 `tool_call_id` 关联到此前的工具调用

**nlohmann/json：**
- 通过 ADL 注入 `to_json` / `from_json` 自由函数
- `json::at` vs `operator[]`、`get<T>()`、`contains`、`is_null`

---

## 背景知识

### 为什么是 variant

一条消息"要么是 system，要么是 user，要么是 assistant，要么是 tool"——四选一，且每种携带的数据不同。表达这种"和类型"有几种办法：

- **继承 + 虚函数**：传统 OOP 写法，但需要堆分配、指针、虚表，且"消息种类"是封闭有限集合，多态的开放性用不上。
- **一个大 struct + 一堆可选字段**：`role` 字段 + 所有字段都 optional。简单但松散——编译器不帮你保证"user 消息不会有 tool_call_id"。
- **`std::variant`**：✅ 值语义、栈上存储、编译期穷尽检查。每种角色是独立 struct，variant 保证任意时刻恰好持有其中一种。

我们选 variant。

### 消息的 JSON 形态

对齐 OpenAI / DeepSeek 协议：

```json
{"role":"system","content":"You are helpful."}
{"role":"user","content":"What time is it?"}
{"role":"assistant","content":null,"tool_calls":[
    {"id":"call_1","type":"function",
     "function":{"name":"get_time","arguments":"{}"}}]}
{"role":"tool","content":"12:00","tool_call_id":"call_1"}
```

注意 `function.arguments` 是**字符串里再套一层 JSON**——OpenAI 协议如此。本 lab 原样存成 `std::string`，不解析（解析留到 Lab 4）。

---

## 任务清单

按 [`docs/superpowers/plans/2026-05-21-lab01-message-variant.md`](../../docs/superpowers/plans/2026-05-21-lab01-message-variant.md) 执行。关键产物：

| 文件 | 责任 |
|---|---|
| `include/cppagents/lab01/message.hpp` | 四个消息 struct、`ToolCall`、`Message` variant、`Role` enum |
| `include/cppagents/lab01/overload.hpp` | `std::visit` 的 overload 模式 helper |
| `include/cppagents/lab01/message_json.hpp` | `to_json` / `from_json` 声明 |
| `src/message.cpp` | `role()`、`to_string(Role)` |
| `src/message_json.cpp` | 全部序列化实现 |

---

## C++ 新特性提示

### 1. `std::variant` —— 和类型

```cpp
using Message = std::variant<SystemMessage, UserMessage,
                             AssistantMessage, ToolMessage>;

Message msg = UserMessage{"hello"};   // 直接用某个 alternative 赋值
```

- variant **任意时刻恰好持有一个** alternative，且知道是哪个（`msg.index()`）。
- 取值：`std::get<UserMessage>(msg)`——类型不对会抛 `std::bad_variant_access`。
- 想安全试探：`std::get_if<UserMessage>(&msg)`——返回指针，不匹配则 `nullptr`。
- variant 默认构造时持有**第一个** alternative，所以把最"无害"的类型放第一位（我们放 `SystemMessage`）。

### 2. `std::visit` + overload 模式 —— 类型分发

直接 `if (get_if<A>) ... else if (get_if<B>) ...` 能用但啰嗦，而且新增 alternative 时编译器不提醒你漏处理。`std::visit` 是正道：

```cpp
Role role(const Message& msg) {
    return std::visit(overload{
        [](const SystemMessage&)    { return Role::System; },
        [](const UserMessage&)      { return Role::User; },
        [](const AssistantMessage&) { return Role::Assistant; },
        [](const ToolMessage&)      { return Role::Tool; },
    }, msg);
}
```

如果你漏写一个 alternative 的 lambda，**编译期报错**——这就是 variant 比"大 struct + optional"强的地方。

`overload` 是什么？它把多个 lambda 用多继承拼成一个可调用对象：

```cpp
template <class... Ts>
struct overload : Ts... { using Ts::operator()...; };
template <class... Ts>
overload(Ts...) -> overload<Ts...>;   // C++17 推导指引
```

- `struct overload : Ts...`——**变参基类**，继承每个 lambda。
- `using Ts::operator()...;`——**变参 using 声明**，把每个 lambda 的 `operator()` 都引入进来，于是 `overload` 对象能按参数类型重载分发。
- 第二行的**推导指引**让你能写 `overload{lambda1, lambda2}` 而不用手填模板参数。

这是 C++17 里 `std::visit` 的标准搭配写法，记住它。

### 3. `std::optional` —— 可能没有的字段

`AssistantMessage::content` 是 `std::optional<std::string>`：assistant 消息可能只有文本、只有工具调用、或两者都有。

```cpp
std::optional<std::string> content;

if (content.has_value()) { use(*content); }   // 解引用取值
content = "hi";          // 赋值
content = std::nullopt;  // 显式置空
content.value_or("");    // 取值或默认
```

不要用 `content == ""` 表示"没有内容"——空字符串和"无字符串"是两回事。`optional` 让这个区别显式化。

### 4. `enum class` —— 强类型枚举

```cpp
enum class Role { System, User, Assistant, Tool };
```

对比老式 `enum`：

- 不会隐式转成 `int`（`Role::User + 1` 编译不过——这是好事）。
- 枚举名有作用域（必须写 `Role::User`，不污染外层命名空间）。
- 不同 enum class 之间不会意外比较。

### 5. C++20 designated initializers —— 指定初始化器

```cpp
auto tc = ToolCall{.id = "call_1", .name = "get_time", .arguments = "{}"};
auto am = AssistantMessage{.content = "hi"};   // tool_calls 自动为空 vector
```

- 必须按**成员声明顺序**写。
- 没写到的成员被值初始化（string→空串，vector→空，optional→nullopt）。
- 只对 aggregate（聚合类型）有效——我们的 struct 都是聚合。

### 6. C++20 defaulted `operator==`

```cpp
struct SystemMessage {
    std::string content;
    bool operator==(const SystemMessage&) const = default;
};
```

`= default` 让编译器逐成员生成 `==`。更妙的是：`std::variant` 只要**所有 alternative 都可比较**，它自己就自动可比较——所以 `Message` 的 `==` 不用你写。这让 round-trip 测试 `EXPECT_EQ(original, parsed)` 成为可能。

### 7. 结构化绑定 —— 拆解 struct

```cpp
const ToolCall& tc = ...;
const auto& [id, name, args] = tc;   // 一次性拆出三个成员
```

按成员声明顺序绑定。注意用 `auto&` 避免拷贝。

---

## nlohmann/json 用法提示

本 lab 首次引入 nlohmann/json（通过 FetchContent 拉取）。

### ADL 注入：to_json / from_json

要让 nlohmann 知道怎么序列化你的类型，在**该类型所在的命名空间**里定义两个自由函数：

```cpp
namespace cppagents::lab01 {
    void to_json(nlohmann::json& j, const ToolCall& tc);
    void from_json(const nlohmann::json& j, ToolCall& tc);
}
```

nlohmann 通过 ADL（实参依赖查找）找到它们。之后就能：

```cpp
nlohmann::json j = tc;          // 调用 to_json
ToolCall tc2 = j.get<ToolCall>(); // 调用 from_json
```

`from_json` 要求类型可默认构造（我们的 struct 都满足）。

### at vs operator[]

```cpp
j.at("role")    // 键不存在 → 抛 json::out_of_range 异常
j["role"]       // 读时键不存在 → 未定义/插入 null；写时自动创建键
```

**解析外部数据时一律用 `at`**——你希望畸形输入立刻炸出来，而不是悄悄拿到 null。

### 其他常用 API

```cpp
j.get<std::string>()        // 转成 C++ 类型
j.get_to(some_variable)     // 转换并写入变量（省一次类型名）
j.contains("tool_calls")    // 键是否存在
j.at("content").is_null()   // 值是否为 JSON null
json::array({ ... })        // 构造数组
```

---

## gtest 用法提示

本 lab 测试会用到 Lab 0 之外的两个新点：

### EXPECT_THROW —— 断言抛异常

```cpp
EXPECT_THROW(j.get<Message>(), std::exception);
```

第一个参数是要执行的语句，第二个是期望抛出的异常类型（或其基类）。语句没抛、或抛了别的类型，测试失败。

### 用循环跑表驱动测试

round-trip 测试对五种消息做同样的事，与其复制五遍，不如：

```cpp
std::vector<Message> originals = { /* ... */ };
for (const auto& original : originals) {
    nlohmann::json j = original;
    Message back = j.get<Message>();
    EXPECT_EQ(original, back);
}
```

失败时配合 `SCOPED_TRACE` 能定位是哪条；本 lab 先用最朴素的循环，够用。

---

## 如何验证

```bash
./scripts/run_all_tests.sh lab01
```

或手动：

```bash
cmake -B build -S . -DCPPAGENTS_LAB=lab01
cmake --build build
ctest --test-dir build --output-on-failure
```

**期望：** 2 个测试可执行文件（`lab01_message_test`、`lab01_message_json_test`）全部通过。

---

## 延伸阅读

- [cppreference: `std::variant`](https://en.cppreference.com/w/cpp/utility/variant)
- [cppreference: `std::visit`](https://en.cppreference.com/w/cpp/utility/variant/visit) —— 页面底部有 overload 模式示例
- [cppreference: `std::optional`](https://en.cppreference.com/w/cpp/utility/optional)
- [cppreference: structured bindings](https://en.cppreference.com/w/cpp/language/structured_binding)
- [cppreference: designated initializers](https://en.cppreference.com/w/cpp/language/aggregate_initialization#Designated_initializers)
- [nlohmann/json: Arbitrary Type Conversions](https://github.com/nlohmann/json#arbitrary-types-conversions)
- [DeepSeek API 文档](https://api-docs.deepseek.com/zh-cn/) —— 看 Create Chat Completion 的 messages 字段

---

## 毕业到 `common/`

本 lab 完成后，`message.hpp`、`message_json.hpp`、`overload.hpp` 及其实现是后续每个 lab 都要用的核心类型。它们会在 **Lab 2** 的实现计划里被"毕业"到 `common/cppagents/`，届时把命名空间从 `cppagents::lab01` 收敛到 `cppagents`。本 lab 暂时保留在 `lab01` 命名空间下。

**下一站：** Lab 2 —— JSON 与 nlohmann/json（完整的 chat completion 请求/响应封装）。
````

- [ ] **Step 1.2：提交**

```bash
git add labs/lab01_message_variant/README.md
git commit -m "docs(lab01): add lab guide for message variant"
```

---

## Task 2：引入 nlohmann/json + 接入顶层 CMake

**Files:**
- Create: `cmake/FetchJson.cmake`
- Modify: `CMakeLists.txt`

- [ ] **Step 2.1：创建 nlohmann/json FetchContent helper**

写入 `/Users/afourseven/GitSpace/cppagents/cmake/FetchJson.cmake`：

```cmake
# Pulls nlohmann/json at configure time via FetchContent.
# Pinned to a known release tag for reproducibility.

include(FetchContent)

set(JSON_VERSION v3.11.3)

# nlohmann/json's own test suite — we don't need it.
set(JSON_BuildTests OFF CACHE INTERNAL "")

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG ${JSON_VERSION}
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(nlohmann_json)
```

- [ ] **Step 2.2：在顶层 CMakeLists.txt 接入 FetchJson**

打开 `/Users/afourseven/GitSpace/cppagents/CMakeLists.txt`，找到这一行：

```cmake
include(FetchGoogleTest)
```

在它**下面**加一行，使这两行变成：

```cmake
include(FetchGoogleTest)
include(FetchJson)
```

- [ ] **Step 2.3：在顶层 CMakeLists.txt 注册 lab01**

在同一个文件里找到这一行：

```cmake
set(ALL_LABS lab00_skeleton)
```

改成：

```cmake
set(ALL_LABS lab00_skeleton lab01_message_variant)
```

- [ ] **Step 2.4：验证 configure 通过（lab01 子目录还不存在，预期在 add_subdirectory 处失败）**

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
cmake -B build -S .
```

期望：configure 时先成功下载 nlohmann/json 到 `build/_deps/`，然后在 `add_subdirectory(labs/lab01_message_variant)` 处失败——提示该目录的 `CMakeLists.txt` 不存在。这证明 FetchJson 接好了，Task 3 会补上子目录。

- [ ] **Step 2.5：提交**

```bash
git add cmake/FetchJson.cmake CMakeLists.txt
git commit -m "build: add nlohmann/json via FetchContent, register lab01"
```

---

## Task 3：消息领域类型 + role() / to_string()（TDD）

**Files:**
- Create: `labs/lab01_message_variant/include/cppagents/lab01/message.hpp`
- Create: `labs/lab01_message_variant/include/cppagents/lab01/overload.hpp`
- Create: `labs/lab01_message_variant/CMakeLists.txt`
- Create: `labs/lab01_message_variant/tests/message_test.cpp`
- Create: `labs/lab01_message_variant/src/message.cpp`

- [ ] **Step 3.1：写领域类型头文件**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/include/cppagents/lab01/message.hpp`：

```cpp
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cppagents::lab01 {

struct SystemMessage {
    std::string content;
    bool operator==(const SystemMessage&) const = default;
};

struct UserMessage {
    std::string content;
    bool operator==(const UserMessage&) const = default;
};

// One entry of an assistant message's tool_calls array.
// `arguments` holds a JSON-encoded object as a raw string (OpenAI protocol);
// parsing it is deferred to Lab 4.
struct ToolCall {
    std::string id;
    std::string name;
    std::string arguments;
    bool operator==(const ToolCall&) const = default;
};

// An assistant turn may carry text, tool calls, or both.
// `content` is nullopt when the assistant only wants to call tools.
struct AssistantMessage {
    std::optional<std::string> content;
    std::vector<ToolCall> tool_calls;
    bool operator==(const AssistantMessage&) const = default;
};

// The result fed back after a tool runs; tool_call_id links it to the
// originating ToolCall.
struct ToolMessage {
    std::string content;
    std::string tool_call_id;
    bool operator==(const ToolMessage&) const = default;
};

// SystemMessage is first so a default-constructed Message is a (harmless)
// empty system message.
using Message = std::variant<SystemMessage, UserMessage,
                             AssistantMessage, ToolMessage>;

enum class Role { System, User, Assistant, Tool };

// Which role does this message carry?
Role role(const Message& msg);

// Wire-format string for a role ("system" / "user" / "assistant" / "tool").
std::string_view to_string(Role r);

}  // namespace cppagents::lab01
```

- [ ] **Step 3.2：写 overload helper 头文件**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/include/cppagents/lab01/overload.hpp`：

```cpp
#pragma once

namespace cppagents::lab01 {

// The "overload pattern": bundle several lambdas into a single callable so
// std::visit can dispatch on a variant's active alternative.
template <class... Ts>
struct overload : Ts... {
    using Ts::operator()...;
};

// Deduction guide (C++17): lets `overload{lambda1, lambda2, ...}` work
// without spelling out the template arguments.
template <class... Ts>
overload(Ts...) -> overload<Ts...>;

}  // namespace cppagents::lab01
```

- [ ] **Step 3.3：写 Lab 1 的 CMakeLists.txt**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/CMakeLists.txt`：

```cmake
# Lab 1 — Message types & std::variant

add_library(lab01_message
    src/message.cpp
    src/message_json.cpp
)

target_include_directories(lab01_message PUBLIC include)
target_compile_features(lab01_message PUBLIC cxx_std_20)
target_link_libraries(lab01_message PUBLIC nlohmann_json::nlohmann_json)

cppagents_add_gtest(lab01_message_test
    SOURCES tests/message_test.cpp
    LINKS lab01_message
)

cppagents_add_gtest(lab01_message_json_test
    SOURCES tests/message_json_test.cpp
    LINKS lab01_message
)
```

> 注意：`CMakeLists.txt` 现在就引用了 `src/message_json.cpp` 和 `tests/message_json_test.cpp`，它们在 Task 4 才创建。所以 Task 3 的构建会失败在"找不到 message_json.cpp"——这是预期的。如果你想让 Task 3 单独可构建，可以临时只列 `src/message.cpp` 和 `message_test`，等 Task 4 再补全；但更简单的做法是接受 Task 3 末尾构建不过，直接在 Task 4 一起验证。本计划采用后者，Step 3.6 用"只编译目标"的方式绕开。

- [ ] **Step 3.4：写 message_test.cpp**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/tests/message_test.cpp`：

```cpp
#include <gtest/gtest.h>

#include <variant>

#include "cppagents/lab01/message.hpp"

using namespace cppagents::lab01;

TEST(Lab01Message, ConstructSystem) {
    Message msg = SystemMessage{"You are helpful."};
    EXPECT_EQ(role(msg), Role::System);
}

TEST(Lab01Message, ConstructUser) {
    Message msg = UserMessage{"Hello"};
    EXPECT_EQ(role(msg), Role::User);
}

TEST(Lab01Message, ConstructAssistantTextOnly) {
    Message msg = AssistantMessage{.content = "Hi there"};
    EXPECT_EQ(role(msg), Role::Assistant);

    const auto& am = std::get<AssistantMessage>(msg);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "Hi there");
    EXPECT_TRUE(am.tool_calls.empty());
}

TEST(Lab01Message, ConstructAssistantWithToolCalls) {
    AssistantMessage am;
    am.content = std::nullopt;
    am.tool_calls.push_back(
        ToolCall{.id = "call_1", .name = "get_time", .arguments = "{}"});
    Message msg = am;

    EXPECT_EQ(role(msg), Role::Assistant);
    const auto& got = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(got.content.has_value());
    ASSERT_EQ(got.tool_calls.size(), 1u);

    // structured bindings over a plain struct
    const auto& [id, name, args] = got.tool_calls.front();
    EXPECT_EQ(id, "call_1");
    EXPECT_EQ(name, "get_time");
    EXPECT_EQ(args, "{}");
}

TEST(Lab01Message, ConstructTool) {
    Message msg = ToolMessage{.content = "12:00", .tool_call_id = "call_1"};
    EXPECT_EQ(role(msg), Role::Tool);
}

TEST(Lab01Message, RoleToString) {
    EXPECT_EQ(to_string(Role::System), "system");
    EXPECT_EQ(to_string(Role::User), "user");
    EXPECT_EQ(to_string(Role::Assistant), "assistant");
    EXPECT_EQ(to_string(Role::Tool), "tool");
}

TEST(Lab01Message, EqualityIsDefaulted) {
    Message a = UserMessage{"hi"};
    Message b = UserMessage{"hi"};
    Message c = UserMessage{"bye"};
    Message d = SystemMessage{"hi"};
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
    EXPECT_NE(a, d);  // different alternative => not equal
}
```

- [ ] **Step 3.5：写 message.cpp**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/src/message.cpp`：

```cpp
#include "cppagents/lab01/message.hpp"

#include <variant>

#include "cppagents/lab01/overload.hpp"

namespace cppagents::lab01 {

Role role(const Message& msg) {
    return std::visit(overload{
        [](const SystemMessage&)    { return Role::System; },
        [](const UserMessage&)      { return Role::User; },
        [](const AssistantMessage&) { return Role::Assistant; },
        [](const ToolMessage&)      { return Role::Tool; },
    }, msg);
}

std::string_view to_string(Role r) {
    switch (r) {
        case Role::System:    return "system";
        case Role::User:      return "user";
        case Role::Assistant: return "assistant";
        case Role::Tool:      return "tool";
    }
    return "unknown";  // unreachable for a valid Role value
}

}  // namespace cppagents::lab01
```

- [ ] **Step 3.6：先单独验证 message_test 能编过、能跑（绕开尚未存在的 json 文件）**

因为 `CMakeLists.txt` 引用了 Task 4 才创建的文件，整体 `cmake --build build` 此刻会失败。我们用 CMake 的"只构建指定 target"来单独验证 Task 3：

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
cmake -B build -S . -DCPPAGENTS_LAB=lab01
```

期望：configure **失败**，提示找不到 `src/message_json.cpp`（CMake 在 configure 阶段就会校验源文件存在）。

**这说明 Task 3 必须和 Task 4 一起完成才能构建。** 因此 Task 3 到此先只提交代码，构建验证统一放到 Task 4 的 Step 4.5 / 4.6。

- [ ] **Step 3.7：提交**

```bash
git add labs/lab01_message_variant/include labs/lab01_message_variant/CMakeLists.txt \
        labs/lab01_message_variant/tests/message_test.cpp \
        labs/lab01_message_variant/src/message.cpp
git commit -m "feat(lab01): add Message domain types and role()/to_string()"
```

---

## Task 4：JSON 序列化层（TDD）

**Files:**
- Create: `labs/lab01_message_variant/include/cppagents/lab01/message_json.hpp`
- Create: `labs/lab01_message_variant/tests/message_json_test.cpp`
- Create: `labs/lab01_message_variant/src/message_json.cpp`

- [ ] **Step 4.1：写序列化层头文件**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/include/cppagents/lab01/message_json.hpp`：

```cpp
#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/lab01/message.hpp"

namespace cppagents::lab01 {

// nlohmann/json hooks. They MUST live in the same namespace as the types
// they serialize so that nlohmann finds them via ADL.

void to_json(nlohmann::json& j, const ToolCall& tc);
void from_json(const nlohmann::json& j, ToolCall& tc);

void to_json(nlohmann::json& j, const SystemMessage& m);
void to_json(nlohmann::json& j, const UserMessage& m);
void to_json(nlohmann::json& j, const AssistantMessage& m);
void to_json(nlohmann::json& j, const ToolMessage& m);

void to_json(nlohmann::json& j, const Message& msg);
void from_json(const nlohmann::json& j, Message& msg);

}  // namespace cppagents::lab01
```

- [ ] **Step 4.2：写 message_json_test.cpp**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/tests/message_json_test.cpp`：

```cpp
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <vector>

#include "cppagents/lab01/message.hpp"
#include "cppagents/lab01/message_json.hpp"

using namespace cppagents::lab01;
using nlohmann::json;

TEST(Lab01MessageJson, SystemToJson) {
    json j = Message{SystemMessage{"You are helpful."}};
    EXPECT_EQ(j.at("role"), "system");
    EXPECT_EQ(j.at("content"), "You are helpful.");
}

TEST(Lab01MessageJson, UserToJson) {
    json j = Message{UserMessage{"Hello"}};
    EXPECT_EQ(j.at("role"), "user");
    EXPECT_EQ(j.at("content"), "Hello");
}

TEST(Lab01MessageJson, AssistantTextToJson) {
    json j = Message{AssistantMessage{.content = "Hi"}};
    EXPECT_EQ(j.at("role"), "assistant");
    EXPECT_EQ(j.at("content"), "Hi");
    EXPECT_FALSE(j.contains("tool_calls"));
}

TEST(Lab01MessageJson, AssistantToolCallToJson) {
    AssistantMessage am;
    am.content = std::nullopt;
    am.tool_calls.push_back(
        ToolCall{.id = "call_1", .name = "get_time", .arguments = "{}"});
    json j = Message{am};

    EXPECT_EQ(j.at("role"), "assistant");
    EXPECT_TRUE(j.at("content").is_null());
    ASSERT_TRUE(j.contains("tool_calls"));
    ASSERT_EQ(j.at("tool_calls").size(), 1u);

    const json& tc = j.at("tool_calls").at(0);
    EXPECT_EQ(tc.at("id"), "call_1");
    EXPECT_EQ(tc.at("type"), "function");
    EXPECT_EQ(tc.at("function").at("name"), "get_time");
    EXPECT_EQ(tc.at("function").at("arguments"), "{}");
}

TEST(Lab01MessageJson, ToolToJson) {
    json j = Message{ToolMessage{.content = "12:00", .tool_call_id = "call_1"}};
    EXPECT_EQ(j.at("role"), "tool");
    EXPECT_EQ(j.at("content"), "12:00");
    EXPECT_EQ(j.at("tool_call_id"), "call_1");
}

TEST(Lab01MessageJson, FromJsonUser) {
    json j = {{"role", "user"}, {"content", "Hello"}};
    Message msg = j.get<Message>();
    EXPECT_EQ(role(msg), Role::User);
    EXPECT_EQ(std::get<UserMessage>(msg).content, "Hello");
}

TEST(Lab01MessageJson, FromJsonAssistantToolCall) {
    json j = {
        {"role", "assistant"},
        {"content", nullptr},
        {"tool_calls", json::array({
            {
                {"id", "call_9"},
                {"type", "function"},
                {"function", {{"name", "search"},
                              {"arguments", "{\"q\":\"x\"}"}}},
            },
        })},
    };
    Message msg = j.get<Message>();
    const auto& am = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(am.content.has_value());
    ASSERT_EQ(am.tool_calls.size(), 1u);
    EXPECT_EQ(am.tool_calls[0].id, "call_9");
    EXPECT_EQ(am.tool_calls[0].name, "search");
    EXPECT_EQ(am.tool_calls[0].arguments, "{\"q\":\"x\"}");
}

TEST(Lab01MessageJson, FromJsonToolMessage) {
    json j = {{"role", "tool"},
              {"content", "12:00"},
              {"tool_call_id", "call_1"}};
    Message msg = j.get<Message>();
    const auto& tm = std::get<ToolMessage>(msg);
    EXPECT_EQ(tm.content, "12:00");
    EXPECT_EQ(tm.tool_call_id, "call_1");
}

TEST(Lab01MessageJson, UnknownRoleThrows) {
    json j = {{"role", "wizard"}, {"content", "poof"}};
    EXPECT_THROW(j.get<Message>(), std::exception);
}

TEST(Lab01MessageJson, RoundTripAllRoles) {
    std::vector<Message> originals;
    originals.push_back(SystemMessage{"sys prompt"});
    originals.push_back(UserMessage{"a question"});
    originals.push_back(AssistantMessage{.content = "an answer"});
    {
        AssistantMessage am;
        am.content = std::nullopt;
        am.tool_calls.push_back(
            ToolCall{.id = "c1", .name = "f", .arguments = "{}"});
        originals.push_back(am);
    }
    originals.push_back(
        ToolMessage{.content = "result", .tool_call_id = "c1"});

    for (const auto& original : originals) {
        json j = original;
        Message back = j.get<Message>();
        EXPECT_EQ(original, back);
    }
}
```

- [ ] **Step 4.3：写 message_json.cpp（实现）**

写入 `/Users/afourseven/GitSpace/cppagents/labs/lab01_message_variant/src/message_json.cpp`：

```cpp
#include "cppagents/lab01/message_json.hpp"

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace cppagents::lab01 {

void to_json(nlohmann::json& j, const ToolCall& tc) {
    j = nlohmann::json{
        {"id", tc.id},
        {"type", "function"},
        {"function", {{"name", tc.name}, {"arguments", tc.arguments}}},
    };
}

void from_json(const nlohmann::json& j, ToolCall& tc) {
    j.at("id").get_to(tc.id);
    const auto& fn = j.at("function");
    fn.at("name").get_to(tc.name);
    fn.at("arguments").get_to(tc.arguments);
}

void to_json(nlohmann::json& j, const SystemMessage& m) {
    j = nlohmann::json{{"role", "system"}, {"content", m.content}};
}

void to_json(nlohmann::json& j, const UserMessage& m) {
    j = nlohmann::json{{"role", "user"}, {"content", m.content}};
}

void to_json(nlohmann::json& j, const AssistantMessage& m) {
    j = nlohmann::json{{"role", "assistant"}};
    // OpenAI requires the content key to be present, possibly null.
    if (m.content.has_value()) {
        j["content"] = *m.content;
    } else {
        j["content"] = nullptr;
    }
    // Only emit tool_calls when there is at least one.
    if (!m.tool_calls.empty()) {
        j["tool_calls"] = m.tool_calls;
    }
}

void to_json(nlohmann::json& j, const ToolMessage& m) {
    j = nlohmann::json{
        {"role", "tool"},
        {"content", m.content},
        {"tool_call_id", m.tool_call_id},
    };
}

void to_json(nlohmann::json& j, const Message& msg) {
    // Dispatch to the active alternative's own to_json overload.
    std::visit([&j](const auto& m) { to_json(j, m); }, msg);
}

void from_json(const nlohmann::json& j, Message& msg) {
    const std::string role = j.at("role").get<std::string>();

    if (role == "system") {
        msg = SystemMessage{j.at("content").get<std::string>()};
    } else if (role == "user") {
        msg = UserMessage{j.at("content").get<std::string>()};
    } else if (role == "assistant") {
        AssistantMessage am;
        if (j.contains("content") && !j.at("content").is_null()) {
            am.content = j.at("content").get<std::string>();
        }
        if (j.contains("tool_calls")) {
            am.tool_calls =
                j.at("tool_calls").get<std::vector<ToolCall>>();
        }
        msg = std::move(am);
    } else if (role == "tool") {
        msg = ToolMessage{
            j.at("content").get<std::string>(),
            j.at("tool_call_id").get<std::string>(),
        };
    } else {
        throw std::invalid_argument("unknown message role: " + role);
    }
}

}  // namespace cppagents::lab01
```

- [ ] **Step 4.4：构建 Lab 1（首次完整构建）**

执行：
```bash
cd /Users/afourseven/GitSpace/cppagents
rm -rf build
cmake -B build -S . -DCPPAGENTS_LAB=lab01
cmake --build build
```

期望：构建成功，生成 `build/labs/lab01_message_variant/lab01_message_test` 与 `lab01_message_json_test` 两个可执行文件。

- [ ] **Step 4.5：运行测试**

执行：
```bash
ctest --test-dir build --output-on-failure
```

期望：
```
100% tests passed, 0 tests failed out of 2
```

如要看每个 case 的明细：
```bash
./build/labs/lab01_message_variant/lab01_message_test
./build/labs/lab01_message_variant/lab01_message_json_test
```

- [ ] **Step 4.6：跑全量测试，确认没有破坏 Lab 0**

执行：
```bash
./scripts/run_all_tests.sh
```

期望：`100% tests passed, 0 tests failed out of 3`（Lab 0 的 1 个 + Lab 1 的 2 个）。

- [ ] **Step 4.7：提交**

```bash
git add labs/lab01_message_variant/include/cppagents/lab01/message_json.hpp \
        labs/lab01_message_variant/tests/message_json_test.cpp \
        labs/lab01_message_variant/src/message_json.cpp
git commit -m "feat(lab01): add JSON serialization with round-trip support"
```

---

## Task 5：更新顶层 README 的 lab 索引

**Files:**
- Modify: `README.md`

- [ ] **Step 5.1：更新 lab 索引表**

打开 `/Users/afourseven/GitSpace/cppagents/README.md`，找到 Lab 索引表：

```markdown
| Lab | 主题 | 状态 |
|---|---|---|
| [Lab 0](labs/lab00_skeleton/README.md) | 项目骨架与 CMake | ✅ |
```

在 Lab 0 那一行下面加一行，使表格变成：

```markdown
| Lab | 主题 | 状态 |
|---|---|---|
| [Lab 0](labs/lab00_skeleton/README.md) | 项目骨架与 CMake | ✅ |
| [Lab 1](labs/lab01_message_variant/README.md) | 消息类型与 std::variant | ✅ |
```

- [ ] **Step 5.2：提交**

```bash
git add README.md
git commit -m "docs: add Lab 1 to README lab index"
```

---

## 验收标准（Lab 1 完成的判定）

- [ ] `cmake -B build -S .` 干净 configure（首次会下载 nlohmann/json）
- [ ] `cmake --build build` 在 clang / gcc 下零警告通过
- [ ] `./scripts/run_all_tests.sh` 报告 `100% tests passed, 0 tests failed out of 3`
- [ ] `lab01_message_test` 覆盖：四种角色构造、`role()`、`to_string(Role)`、defaulted `operator==`
- [ ] `lab01_message_json_test` 覆盖：四种角色 `to_json`、`from_json`、未知 role 抛异常、五种消息 JSON round-trip
- [ ] `labs/lab01_message_variant/README.md` 存在，含展开的 C++ 特性提示与 nlohmann/json 用法提示
- [ ] git log 有 5 个小而聚焦的 commit

全过之后，Lab 1 完成。Lab 2 的实现计划会把 `Message` 类型族毕业到 `common/`，并在其上封装完整的 chat completion 请求/响应体。

---

## 自检记录

- **Spec 覆盖**：spec 中 Lab 1 的 C++ 点（variant+visit / optional / 强类型 enum / 结构化绑定）均有对应任务与测试；额外覆盖了 spec 未列但同属"现代 C++"的 designated initializers 与 defaulted `operator==`（让 round-trip 测试成立，必要）。spec 中 Lab 1 的 "to_json/from_json" 在 Task 4 实现。
- **与 Lab 2 的边界**：本 lab 只做**单条消息**的序列化；完整请求体（messages 数组 + model + temperature + tools）与响应体解析属于 Lab 2，不在本计划内。
- **类型一致性**：`role()`、`to_string(Role)`、`Message`、`ToolCall` 字段名（`id` / `name` / `arguments`）在 header、实现、测试三处一致。
- **已知风险**：`Message` 走 ADL 的 `to_json`/`from_json` 与 nlohmann 3.11 内建的 `std::variant` 支持并存——ADL 自由函数优先级更高，会被正确选中。若构建期出现 variant 相关的歧义错误，改用具名函数 `message_to_json` / `message_from_json` 即可，属小范围调整。
