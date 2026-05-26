# Lab 2 —— JSON 与 chat completion 完整封装

本 lab 做两件事：

1. **毕业 Lab 1 的代码**——把 `cppagents::lab01::` 收敛到 `cppagents::`，物理位置从 `labs/lab01_message_variant/` 搬到 `common/`。这是 cppagents 项目的"毕业机制"首次落地，之后每个稳定下来的 lab 都会经历类似过程。
2. **在 Message 之上盖请求/响应封装**——`ChatRequest`、`ChatResponse`、`Choice`、`Usage`，并实现完整 JSON 序列化。完成后你就能"组装一次 chat 请求 → 解析一次响应"，距离真正打 DeepSeek API 只差一个 HTTP 客户端（Lab 3）。

> graduation 那一步已经由 assistant 在脚手架阶段一次性完成；你需要 review 一下搬过去的代码，确认行为不变。剩下的部分（CMake、`chat_json.cpp`）由你亲手实现。

---

## 学习目标

**C++：**
- 进一步使用 nlohmann/json：`get_to`、`contains`、容器自动序列化
- 用 `std::optional` 表达请求里的"可选参数"
- 在领域类型层与序列化层之间做关注点分离
- C++ raw string literal `R"json(...)json"` 写多行测试 fixture

**Agent：**
- chat completion 请求体的最小可用结构：model + messages + (optional) temperature/max_tokens
- 响应体结构：id / model / choices[] / usage
- `finish_reason` 的语义：`"stop"` / `"tool_calls"` / `"length"` / ...
- 为什么 `tools` 字段不在本 lab 出现（留给 Lab 4）

**项目工程：**
- "毕业到 common/"是什么、为什么、怎么做
- CMake `add_library` + `target_include_directories(... PUBLIC ...)` 的传染性
- 设 `add_library(... ALIAS ...)` 来给 library 起好看的别名

---

## 背景知识

### chat completion 协议（OpenAI-compatible，DeepSeek 一致）

**请求体（最小）：**

```json
{
    "model": "deepseek-chat",
    "messages": [
        {"role": "user", "content": "Hello"}
    ]
}
```

**请求体（含可选参数）：**

```json
{
    "model": "deepseek-chat",
    "messages": [...],
    "temperature": 0.7,
    "max_tokens": 1024
}
```

**响应体（纯文本）：**

```json
{
    "id": "chatcmpl-abc",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [
        {
            "index": 0,
            "message": {"role": "assistant", "content": "Hello!"},
            "finish_reason": "stop"
        }
    ],
    "usage": {"prompt_tokens": 10, "completion_tokens": 5, "total_tokens": 15}
}
```

**响应体（带 tool_call）：** `choices[0].message.tool_calls` 非空，`finish_reason == "tool_calls"`，且 `content` 为 `null`。

我们的领域类型**故意不存 `object` 和 `created`**——它们对 agent 逻辑无用，存进结构会污染。`from_json` 默认就会忽略未知字段，这是 nlohmann/json 的合理默认。

### 毕业机制：从 `lab01` 到 `common`

毕业后，所有 Lab 1 的类型（`Message`、`SystemMessage`、`UserMessage`、`AssistantMessage`、`ToolMessage`、`ToolCall`、`Role`、`overload`）住在 `cppagents::` 命名空间下、`common/include/cppagents/` 目录下。

物理变化：

| 之前 | 之后 |
|---|---|
| `labs/lab01_message_variant/include/cppagents/lab01/message.hpp` | `common/include/cppagents/message.hpp` |
| `labs/lab01_message_variant/src/message.cpp` | `common/src/message.cpp` |
| `namespace cppagents::lab01 { ... }` | `namespace cppagents { ... }` |
| `#include "cppagents/lab01/message.hpp"` | `#include "cppagents/message.hpp"` |

Lab 1 的 `tests/` 保留——它现在 link 到 `cppagents_common` library，验证毕业后的代码行为没变（回归测试）。Lab 1 的 `include/` 与 `src/` 目录被删除（内容已搬走）。

---

## 任务清单

按 [`docs/superpowers/plans/2026-05-26-lab02-chat-envelope.md`](../../docs/superpowers/plans/2026-05-26-lab02-chat-envelope.md) 执行。脚手架已建好，你需要亲手完成的部分：

| 文件 | 你要做的 |
|---|---|
| `common/CMakeLists.txt` | 按 TODO 完成：定义 `cppagents_common` library、设置 alias、include dir、link nlohmann_json |
| 顶层 `CMakeLists.txt` | 加一行 `add_subdirectory(common)`；把 `lab02_chat_envelope` 加进 `ALL_LABS` |
| `labs/lab01_message_variant/CMakeLists.txt` | 按 TODO 完成：移除原来的 `add_library`，让两个测试 link `cppagents_common` |
| `labs/lab02_chat_envelope/CMakeLists.txt` | 按 TODO 完成：注册两个测试可执行文件，link `cppagents_common` |
| `common/src/chat_json.cpp` | 实现 8 个 `to_json` / `from_json`：`ChatRequest` / `Usage` / `Choice` / `ChatResponse` |

已替你写好、**不用改**的部分：所有头文件、所有测试、本引导文档。`common/` 里搬过来的 Message 代码也由 assistant 重命名好，你可以 review。

---

## C++ / nlohmann/json 提示

### 1. 容器的自动序列化

```cpp
std::vector<Message> messages = {...};
json j;
j["messages"] = messages;   // 触发每个 Message 的 to_json
```

逆向也成立：

```cpp
std::vector<Message> messages = j.at("messages").get<std::vector<Message>>();
// 或更简：
j.at("messages").get_to(messages);
```

只要元素类型有 `to_json`/`from_json`，`std::vector<T>`、`std::map<std::string, T>` 等都"白嫖"成员函数。

### 2. `get_to` 简化反序列化

下面两段等价，但 `get_to` 不用重复写类型名：

```cpp
r.id = j.at("id").get<std::string>();   // 啰嗦
j.at("id").get_to(r.id);                 // 推荐
```

### 3. `nlohmann::json` 对 `std::optional` 的支持

**本 lab 不依赖**——nlohmann 对 optional 的内建支持需要 `#define JSON_USE_IMPLICIT_CONVERSIONS` 等开关，跨版本行为不稳定。我们手写 `has_value()` / `contains()` 分支，最直接、最可读。

```cpp
// to_json: 只在 has_value 时写出字段
if (r.temperature.has_value()) j["temperature"] = *r.temperature;

// from_json: 只在字段存在时读
if (j.contains("temperature"))
    r.temperature = j.at("temperature").get<double>();
```

### 4. 关注点分离：domain vs serialization

注意 `chat.hpp` **不 include** `<nlohmann/json.hpp>`，只用标准库类型。
`chat_json.hpp` 才 include json，提供 ADL hook。

好处：以后写一个只用领域类型、自己写一套序列化（比如 protobuf）的 target，可以只 link `cppagents::common` 而不被 nlohmann 拖进来——只要把 chat_json 拆成独立 library。本 lab 还没这么做，先保留为单一 library；但**头文件层面已经分了**，这是好习惯。

### 5. C++ raw string literal 写 fixture

```cpp
constexpr const char* kFixture = R"json({
    "id": "abc",
    "choices": [{"finish_reason": "stop"}]
})json";
```

- `R"分隔符(...内容...)分隔符"`，分隔符任意（我们用 `json`）。
- 内容里不需要 escape `"` 和换行。
- 分隔符要避免在内容里出现 `)分隔符"`。

写 JSON fixture 时这种语法把可读性拉满。

---

## nlohmann/json 进阶提示

### `from_json` 默认忽略未知字段

我们的 fixture 包含 `"object":"chat.completion"` 和 `"created":<timestamp>`，但 `ChatResponse` 结构里没有这两个字段。`from_json` 只读它知道的键，剩下的**直接忽略**，不报错。

这是 nlohmann/json 的合理默认（HTTP API 演化时，新字段不应该让旧客户端崩）。本 lab 有一个 `IgnoresUnknownFields` 测试专门锁这个行为。

### `at` 抛的异常类型

`j.at("missing")` 抛 `nlohmann::json::out_of_range`，它继承自 `std::exception`。我们 from_json 内 `at()` 任何键失败，整个 `j.get<ChatResponse>()` 都会向外抛。这给"输入数据畸形"提供了天然的失败信号。

---

## gtest 提示

### `EXPECT_DOUBLE_EQ` —— 浮点比较

```cpp
EXPECT_DOUBLE_EQ(j.at("temperature").get<double>(), 0.7);
```

普通 `EXPECT_EQ` 对 double 也能比，但 gtest 有 `EXPECT_DOUBLE_EQ` / `EXPECT_FLOAT_EQ` 专门处理浮点不精确。本 lab 用到一次。

### `EXPECT_NO_THROW` —— 反向断言

```cpp
EXPECT_NO_THROW(j.get<ChatResponse>());
```

断言语句**不抛任何异常**。我们用它锁"未知字段被忽略"行为：解析整个响应不应该爆。

---

## 如何验证

```bash
./scripts/run_all_tests.sh lab02
```

或全量（建议）：

```bash
./scripts/run_all_tests.sh
```

**期望：** Lab 0 (1) + Lab 1 (2) + Lab 2 (2) = **5 个测试可执行文件全部通过**。

如果只想看 Lab 2 的 case 明细：

```bash
./build/labs/lab02_chat_envelope/lab02_chat_request_test
./build/labs/lab02_chat_envelope/lab02_chat_response_test
```

---

## 延伸阅读

- [DeepSeek API: Create Chat Completion](https://api-docs.deepseek.com/zh-cn/api/create-chat-completion)
- [OpenAI Chat Completions Object](https://platform.openai.com/docs/api-reference/chat/object)
- [nlohmann/json: Arbitrary Type Conversions](https://github.com/nlohmann/json#arbitrary-types-conversions)
- [CMake: target_include_directories](https://cmake.org/cmake/help/latest/command/target_include_directories.html) —— PUBLIC / PRIVATE / INTERFACE 三者区别
- [cppreference: raw string literals](https://en.cppreference.com/w/cpp/language/string_literal)

---

## 毕业到 `common/`

`chat.hpp` / `chat_json.hpp` 与其实现**本 lab 直接落在 common/**，因为它们注定要被 Lab 3+ 复用——没必要先放 `lab02` 再搬一次。

后续 lab 的"毕业"模式照此办理：稳定的 API 直接住在 `common/`，lab 目录只放教学用的测试与引导文档。

**下一站：** Lab 3 —— HTTP 客户端与一次性 API 调用（libcurl，第一次真正打通 DeepSeek）。
