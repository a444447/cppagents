# Lab 2 —— JSON 与 chat completion 完整封装 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**目标：** 两件事：(1) 把 Lab 1 的 Message 类型族**毕业**到 `common/`，从 `cppagents::lab01::` 收敛到 `cppagents::`；(2) 在其上构建完整的 chat completion **请求/响应**领域类型（`ChatRequest`、`ChatResponse`、`Choice`、`Usage`）及其 nlohmann/json 序列化。

**架构：** `common/` 成为跨 lab 共享的核心库。`chat.hpp` 是纯领域类型，不依赖 nlohmann/json；`chat_json.hpp/cpp` 提供 ADL hook，分离关注点。Lab 2 的测试用**内联的 DeepSeek 响应 fixture**（C++ raw string literals）验证 `from_json`，不引入磁盘 I/O。

**技术栈：** C++20、nlohmann/json、GoogleTest。

---

## 设计说明

### 关于 tools 字段

OpenAI 协议里 `ChatRequest` 可携带 `tools` 数组（工具描述）。本 lab **不引入** `tools` 字段——它需要 `Tool` 类型，留到 **Lab 4**（工具定义与 JSON Schema）一并设计。本 lab 的响应解析能自然处理"模型回了 tool_call"的情况，因为 `AssistantMessage::tool_calls` 在 Lab 1 已经做好了。

### 关于 finish_reason

DeepSeek/OpenAI 的取值有 `"stop"` / `"tool_calls"` / `"length"` / `"content_filter"` 等。空间开放，且后续逻辑只需要"是不是 `tool_calls`"这种判断，所以**保留成 `std::string`**，不做 enum。

### 关于 fixture 来源

DeepSeek 响应体里有 `"object":"chat.completion"`、`"created":<unix_ts>` 这些字段，我们**解析时忽略**——不存进 C++ 结构、也不报错。测试单独验一条 `EXPECT_NO_THROW` 来锁住这个行为。这避免我们的领域类型被协议噪音污染。

### 关于"毕业"

毕业 = 把代码从 `labs/lab01_message_variant/` 物理移动到 `common/`，并把命名空间从 `cppagents::lab01` 改成 `cppagents`。
- Lab 1 的 `tests/` **保留**在 `labs/lab01_message_variant/tests/`——它们继续作为 Message 类型的回归测试，只是 link 到 `cppagents_common` 库、include 路径从 `cppagents/lab01/X.hpp` 改成 `cppagents/X.hpp`。
- Lab 1 的 `include/` 与 `src/` 目录**删除**（内容已搬走）。
- Lab 1 的 `README.md` 末尾加一行毕业状态。

这也是一次真实世界里很常见的**大型项目重构练习**——把"曾经在某模块里"的代码沉到通用层。

---

## 文件结构

```
cppagents/
├── CMakeLists.txt                          # 修改：add_subdirectory(common) + ALL_LABS 加 lab02
├── README.md                                # 修改：lab 索引加 Lab 2
├── common/                                  # 新增
│   ├── CMakeLists.txt                       # 新增 —— 用户写（骨架 + TODO）
│   ├── include/cppagents/
│   │   ├── message.hpp                      # MOVED + 命名空间改名
│   │   ├── message_json.hpp                 # MOVED + 命名空间改名
│   │   ├── overload.hpp                     # MOVED + 命名空间改名
│   │   ├── chat.hpp                         # 新增 —— 完整声明
│   │   └── chat_json.hpp                    # 新增 —— 完整声明
│   └── src/
│       ├── message.cpp                      # MOVED + 命名空间改名
│       ├── message_json.cpp                 # MOVED + 命名空间改名
│       └── chat_json.cpp                    # 新增 —— 用户写（骨架 + TODO）
├── labs/
│   ├── lab01_message_variant/
│   │   ├── README.md                        # 修改：加毕业说明
│   │   ├── CMakeLists.txt                   # 修改 —— 用户写（骨架；不再 build library）
│   │   ├── include/                         # 删除
│   │   ├── src/                             # 删除
│   │   └── tests/
│   │       ├── message_test.cpp             # 修改：namespace + include 路径
│   │       └── message_json_test.cpp        # 修改：namespace + include 路径
│   └── lab02_chat_envelope/                 # 新增
│       ├── README.md                        # 新增 —— 引导文档
│       ├── CMakeLists.txt                   # 新增 —— 用户写（骨架 + TODO）
│       └── tests/
│           ├── chat_request_test.cpp        # 新增 —— 完整
│           └── chat_response_test.cpp       # 新增 —— 完整（内联 fixture）
```

**各文件职责：**
- `common/include/cppagents/chat.hpp`：`ChatRequest` / `Usage` / `Choice` / `ChatResponse` 四个 struct。纯领域类型，**不依赖 nlohmann/json**。
- `common/include/cppagents/chat_json.hpp`：对上述四个类型的 `to_json` / `from_json` 自由函数声明，依赖 nlohmann/json。
- `common/src/chat_json.cpp`：上述函数定义——用户实现。
- `common/CMakeLists.txt`：定义 `cppagents_common` library，public link `nlohmann_json::nlohmann_json`，用户写。
- `labs/lab02_chat_envelope/CMakeLists.txt`：注册两个测试可执行文件，link `cppagents_common`，用户写。

---

## Task 1：Lab 2 引导文档

**Files:**
- Create: `labs/lab02_chat_envelope/README.md`

- [ ] **Step 1.1：写引导文档（中文，按 Lab 1 模板）**

写入 `labs/lab02_chat_envelope/README.md`（完整内容见 Task 1 后的"附录 A：lab02 README 全文"）。

- [ ] **Step 1.2：提交**

```bash
git add labs/lab02_chat_envelope/README.md
git commit -m "docs(lab02): add lab guide for chat envelope"
```

---

## Task 2：创建 common/ 目录与 CMakeLists 骨架

**Files:**
- Create: `common/CMakeLists.txt`（用户骨架）

- [ ] **Step 2.1：创建目录树**

```bash
mkdir -p common/include/cppagents common/src
```

- [ ] **Step 2.2：写 common/CMakeLists.txt 骨架**

写入 `common/CMakeLists.txt`：

```cmake
# common —— 跨 lab 共享的核心库（cppagents_common）。
#
# TODO(lab02): 完成本文件。
#
# 需要做的事：
#   1. add_library(cppagents_common ...)
#      —— 列入 src/ 下的源文件：message.cpp / message_json.cpp / chat_json.cpp
#
#   2. 给 library 设两个 alias，方便外部 link 时写得更可读：
#        add_library(cppagents::common ALIAS cppagents_common)
#
#   3. target_include_directories(cppagents_common PUBLIC include)
#
#   4. target_compile_features(cppagents_common PUBLIC cxx_std_20)
#
#   5. target_link_libraries(cppagents_common PUBLIC
#        nlohmann_json::nlohmann_json)
#      —— PUBLIC 是因为我们的 message_json.hpp 头文件本身就 include 了
#         <nlohmann/json.hpp>，下游 link cppagents_common 的 target
#         也需要看到 json 头。
```

> 这一步不提交，等 Task 3 把代码搬进来后一起验证再提交。

---

## Task 3：毕业 Lab 1 代码到 common/

**Files:**
- Move: `labs/lab01_message_variant/include/cppagents/lab01/{message,message_json,overload}.hpp` → `common/include/cppagents/`
- Move: `labs/lab01_message_variant/src/{message,message_json}.cpp` → `common/src/`
- Modify: 这些文件内的命名空间与 include 路径
- Delete: `labs/lab01_message_variant/include/`、`labs/lab01_message_variant/src/`
- Modify: `labs/lab01_message_variant/tests/{message_test,message_json_test}.cpp`

> **由我（assistant）在脚手架阶段一次性完成**。这一段是机械的重命名 + 移动，不是 C++ 语法练习；用户只需 review 移动后的代码。

毕业后的关键变化：

1. **命名空间收敛**：所有 `namespace cppagents::lab01 { ... }` → `namespace cppagents { ... }`。
2. **include 路径变更**：所有 `#include "cppagents/lab01/X.hpp"` → `#include "cppagents/X.hpp"`。
3. **tests 文件里的 `using namespace cppagents::lab01;`** → `using namespace cppagents;`。
4. **Lab 1 tests 的 include**: `"cppagents/lab01/message.hpp"` → `"cppagents/message.hpp"`、`"cppagents/lab01/message_json.hpp"` → `"cppagents/message_json.hpp"`。

毕业后文件树：见顶部"文件结构"小节。

- [ ] **Step 3.1：用户 review 我搬过去的代码**

打开 `common/include/cppagents/message.hpp` 等文件，对照原 Lab 1 文件，确认：
- 命名空间是 `cppagents`，不是 `cppagents::lab01`
- include 路径已更新
- 函数声明 / 类型定义内容不变

- [ ] **Step 3.2：提交**

```bash
git add common/include common/src \
        labs/lab01_message_variant/tests \
        labs/lab01_message_variant/README.md
git rm -r labs/lab01_message_variant/include labs/lab01_message_variant/src
git commit -m "refactor: graduate Message types from lab01 to common/"
```

---

## Task 4：顶层 CMake 接入 common，更新 Lab 1 的 CMakeLists

**Files:**
- Modify: `CMakeLists.txt`（顶层）
- Modify: `labs/lab01_message_variant/CMakeLists.txt`（脚手架 + TODO，由用户填）

- [ ] **Step 4.1：顶层 CMakeLists.txt 加 add_subdirectory(common)**

在顶层 `CMakeLists.txt` 中，找到 lab 子目录循环之前的位置，加入：

```cmake
# Shared library used by all labs.
add_subdirectory(common)
```

合适的位置：紧跟在 `include(FetchJson)` 之后，`foreach(lab ${LABS_TO_BUILD})` 之前。

- [ ] **Step 4.2：改 Lab 1 的 CMakeLists.txt 为骨架**

> **由我（assistant）在脚手架阶段重写为骨架 + TODO**，用户按 TODO 填写。

骨架内容是：
- 不再 `add_library(lab01_message ...)`
- 用 `cppagents_add_gtest` 注册两个测试，link `cppagents_common`

填好后的参考实现：

```cmake
# Lab 1 — 测试现在 link 到 common 提供的 cppagents_common library。
cppagents_add_gtest(lab01_message_test
    SOURCES tests/message_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab01_message_json_test
    SOURCES tests/message_json_test.cpp
    LINKS cppagents_common
)
```

- [ ] **Step 4.3：configure + 跑 Lab 1 测试验证毕业没破坏**

```bash
rm -rf build
cmake -B build -S . -DCPPAGENTS_LAB=lab01
cmake --build build
ctest --test-dir build --output-on-failure
```

期望：Lab 1 的两个测试 **2/2 全过**——验证毕业后类型行为不变。

- [ ] **Step 4.4：提交**

```bash
git add CMakeLists.txt labs/lab01_message_variant/CMakeLists.txt
git commit -m "build: wire common into top-level, point lab01 tests at common"
```

---

## Task 5：common 添加 chat 领域类型与 JSON 序列化

**Files:**
- Create: `common/include/cppagents/chat.hpp`（完整，我写）
- Create: `common/include/cppagents/chat_json.hpp`（完整声明，我写）
- Create: `common/src/chat_json.cpp`（骨架 + TODO，用户填）
- Modify: `common/CMakeLists.txt`（用户加 chat_json.cpp 到源文件列表——其实 Task 2 的 TODO 已经提示要加，复查一下）

### chat.hpp 完整内容（我写）

```cpp
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "cppagents/message.hpp"

namespace cppagents {

// One outbound chat completion call to the LLM.
// `tools` is intentionally NOT modelled here — it requires a Tool type
// that arrives in Lab 4. Lab 2 only covers the message envelope.
struct ChatRequest {
    std::string model;                       // e.g. "deepseek-chat"
    std::vector<Message> messages;
    std::optional<double> temperature;       // typically 0..2
    std::optional<int> max_tokens;
    bool operator==(const ChatRequest&) const = default;
};

// Token accounting returned by the API.
struct Usage {
    int prompt_tokens = 0;
    int completion_tokens = 0;
    int total_tokens = 0;
    bool operator==(const Usage&) const = default;
};

// One alternative the model produced. We almost always look at choices[0].
struct Choice {
    int index = 0;
    Message message;
    // "stop" / "tool_calls" / "length" / "content_filter" / ... — kept as
    // a plain string because the value space is open and downstream
    // code only needs equality comparisons.
    std::string finish_reason;
    bool operator==(const Choice&) const = default;
};

// One inbound chat completion response from the LLM.
// We deliberately do NOT model the "object" and "created" fields the
// server sends; they are noise for our purposes and from_json simply
// ignores them.
struct ChatResponse {
    std::string id;
    std::string model;
    std::vector<Choice> choices;
    Usage usage;
    bool operator==(const ChatResponse&) const = default;
};

}  // namespace cppagents
```

### chat_json.hpp 完整内容（我写）

```cpp
#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/chat.hpp"

namespace cppagents {

// ADL hooks for the chat envelope types. Implement in src/chat_json.cpp.

void to_json(nlohmann::json& j, const ChatRequest& r);
void from_json(const nlohmann::json& j, ChatRequest& r);

void to_json(nlohmann::json& j, const Usage& u);
void from_json(const nlohmann::json& j, Usage& u);

void to_json(nlohmann::json& j, const Choice& c);
void from_json(const nlohmann::json& j, Choice& c);

void to_json(nlohmann::json& j, const ChatResponse& r);
void from_json(const nlohmann::json& j, ChatResponse& r);

}  // namespace cppagents
```

### chat_json.cpp 骨架（我建空骨架，用户填）

```cpp
#include "cppagents/chat_json.hpp"

#include "cppagents/message_json.hpp"  // brings Message to_json/from_json into scope

namespace cppagents {

void to_json(nlohmann::json& j, const ChatRequest& r) {
    // TODO(lab02): 序列化为 OpenAI 的请求体：
    //   {"model": r.model, "messages": r.messages}
    //   - temperature / max_tokens 只在 has_value 时写出。
    //   提示：vector<Message> 可以直接赋给 json，会触发 Message 的 to_json。
    (void)j; (void)r;
}

void from_json(const nlohmann::json& j, ChatRequest& r) {
    // TODO(lab02): 与 to_json 对称地还原 ChatRequest。
    //   - model / messages 必有，用 .at() 读。
    //   - temperature / max_tokens 用 j.contains(...) 判断后再读。
    (void)j; (void)r;
}

void to_json(nlohmann::json& j, const Usage& u) {
    // TODO(lab02): {"prompt_tokens":..., "completion_tokens":..., "total_tokens":...}
    (void)j; (void)u;
}

void from_json(const nlohmann::json& j, Usage& u) {
    // TODO(lab02): 反向，用 .at(...).get_to(...) 写得简洁些。
    (void)j; (void)u;
}

void to_json(nlohmann::json& j, const Choice& c) {
    // TODO(lab02): {"index":..., "message":..., "finish_reason":...}
    //   message 字段会触发 Message 的 to_json。
    (void)j; (void)c;
}

void from_json(const nlohmann::json& j, Choice& c) {
    // TODO(lab02): 反向。
    (void)j; (void)c;
}

void to_json(nlohmann::json& j, const ChatResponse& r) {
    // TODO(lab02): {"id":..., "model":..., "choices":[...], "usage":{...}}
    (void)j; (void)r;
}

void from_json(const nlohmann::json& j, ChatResponse& r) {
    // TODO(lab02): 反向。
    //   注意：DeepSeek 响应里有 "object" / "created" 字段，
    //   我们故意不读 —— from_json 直接忽略未知字段是合法的。
    (void)j; (void)r;
}

}  // namespace cppagents
```

### chat_json.cpp 参考实现（用户卡住时对照）

```cpp
void to_json(nlohmann::json& j, const ChatRequest& r) {
    j = nlohmann::json{
        {"model", r.model},
        {"messages", r.messages},
    };
    if (r.temperature.has_value()) j["temperature"] = *r.temperature;
    if (r.max_tokens.has_value())  j["max_tokens"]  = *r.max_tokens;
}

void from_json(const nlohmann::json& j, ChatRequest& r) {
    j.at("model").get_to(r.model);
    j.at("messages").get_to(r.messages);
    if (j.contains("temperature"))
        r.temperature = j.at("temperature").get<double>();
    if (j.contains("max_tokens"))
        r.max_tokens = j.at("max_tokens").get<int>();
}

void to_json(nlohmann::json& j, const Usage& u) {
    j = nlohmann::json{
        {"prompt_tokens", u.prompt_tokens},
        {"completion_tokens", u.completion_tokens},
        {"total_tokens", u.total_tokens},
    };
}

void from_json(const nlohmann::json& j, Usage& u) {
    j.at("prompt_tokens").get_to(u.prompt_tokens);
    j.at("completion_tokens").get_to(u.completion_tokens);
    j.at("total_tokens").get_to(u.total_tokens);
}

void to_json(nlohmann::json& j, const Choice& c) {
    j = nlohmann::json{
        {"index", c.index},
        {"message", c.message},
        {"finish_reason", c.finish_reason},
    };
}

void from_json(const nlohmann::json& j, Choice& c) {
    j.at("index").get_to(c.index);
    j.at("message").get_to(c.message);
    j.at("finish_reason").get_to(c.finish_reason);
}

void to_json(nlohmann::json& j, const ChatResponse& r) {
    j = nlohmann::json{
        {"id", r.id},
        {"model", r.model},
        {"choices", r.choices},
        {"usage", r.usage},
    };
}

void from_json(const nlohmann::json& j, ChatResponse& r) {
    j.at("id").get_to(r.id);
    j.at("model").get_to(r.model);
    j.at("choices").get_to(r.choices);
    j.at("usage").get_to(r.usage);
}
```

- [ ] **Step 5.1：（脚手架阶段我建好）user 在 `chat_json.cpp` 里把 8 个函数写完**

- [ ] **Step 5.2：把 chat_json.cpp 加进 common/CMakeLists.txt 的源列表**

Task 2 的 TODO 已经提示了。检查 `add_library(cppagents_common ...)` 那一行包含 `src/chat_json.cpp`。

- [ ] **Step 5.3：构建验证 common 编过**

```bash
cmake -B build -S .
cmake --build build --target cppagents_common
```

期望：`cppagents_common` library 构建成功，无警告。

- [ ] **Step 5.4：提交**

```bash
git add common/include/cppagents/chat.hpp \
        common/include/cppagents/chat_json.hpp \
        common/src/chat_json.cpp
git commit -m "feat(common): add ChatRequest/ChatResponse/Choice/Usage with JSON hooks"
```

---

## Task 6：Lab 2 测试与 CMakeLists

**Files:**
- Create: `labs/lab02_chat_envelope/CMakeLists.txt`（骨架，用户填）
- Create: `labs/lab02_chat_envelope/tests/chat_request_test.cpp`（完整）
- Create: `labs/lab02_chat_envelope/tests/chat_response_test.cpp`（完整）

### chat_request_test.cpp 完整内容

```cpp
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "cppagents/chat.hpp"
#include "cppagents/chat_json.hpp"

using namespace cppagents;
using nlohmann::json;

TEST(Lab02ChatRequest, MinimalRequestToJson) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(UserMessage{"hi"});

    json j = req;
    EXPECT_EQ(j.at("model"), "deepseek-chat");
    ASSERT_EQ(j.at("messages").size(), 1u);
    EXPECT_EQ(j.at("messages").at(0).at("role"), "user");
    EXPECT_EQ(j.at("messages").at(0).at("content"), "hi");
    EXPECT_FALSE(j.contains("temperature"));
    EXPECT_FALSE(j.contains("max_tokens"));
}

TEST(Lab02ChatRequest, WithOptionalFields) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(SystemMessage{"sys"});
    req.messages.push_back(UserMessage{"hi"});
    req.temperature = 0.7;
    req.max_tokens = 1024;

    json j = req;
    EXPECT_DOUBLE_EQ(j.at("temperature").get<double>(), 0.7);
    EXPECT_EQ(j.at("max_tokens").get<int>(), 1024);
    EXPECT_EQ(j.at("messages").size(), 2u);
}

TEST(Lab02ChatRequest, RoundTrip) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(SystemMessage{"sys"});
    req.messages.push_back(UserMessage{"hi"});
    req.temperature = 0.5;

    json j = req;
    ChatRequest back = j.get<ChatRequest>();
    EXPECT_EQ(req, back);
}
```

### chat_response_test.cpp 完整内容

```cpp
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <variant>

#include "cppagents/chat.hpp"
#include "cppagents/chat_json.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

// Real-world shaped DeepSeek response, assistant returned plain text.
constexpr const char* kTextResponse = R"json({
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
})json";

// Real-world shaped DeepSeek response, assistant emitted a tool_call.
constexpr const char* kToolCallResponse = R"json({
    "id": "chatcmpl-xyz",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [
        {
            "index": 0,
            "message": {
                "role": "assistant",
                "content": null,
                "tool_calls": [
                    {
                        "id": "call_1",
                        "type": "function",
                        "function": {
                            "name": "get_current_time",
                            "arguments": "{}"
                        }
                    }
                ]
            },
            "finish_reason": "tool_calls"
        }
    ],
    "usage": {"prompt_tokens": 30, "completion_tokens": 8, "total_tokens": 38}
})json";

}  // namespace

TEST(Lab02ChatResponse, ParseTextResponse) {
    json j = json::parse(kTextResponse);
    ChatResponse r = j.get<ChatResponse>();

    EXPECT_EQ(r.id, "chatcmpl-abc");
    EXPECT_EQ(r.model, "deepseek-chat");
    ASSERT_EQ(r.choices.size(), 1u);
    EXPECT_EQ(r.choices[0].index, 0);
    EXPECT_EQ(r.choices[0].finish_reason, "stop");

    const auto& msg = r.choices[0].message;
    EXPECT_EQ(role(msg), Role::Assistant);
    const auto& am = std::get<AssistantMessage>(msg);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "Hello!");
    EXPECT_TRUE(am.tool_calls.empty());

    EXPECT_EQ(r.usage.prompt_tokens, 10);
    EXPECT_EQ(r.usage.completion_tokens, 5);
    EXPECT_EQ(r.usage.total_tokens, 15);
}

TEST(Lab02ChatResponse, ParseToolCallResponse) {
    json j = json::parse(kToolCallResponse);
    ChatResponse r = j.get<ChatResponse>();

    EXPECT_EQ(r.choices[0].finish_reason, "tool_calls");

    const auto& msg = r.choices[0].message;
    const auto& am = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(am.content.has_value());
    ASSERT_EQ(am.tool_calls.size(), 1u);
    EXPECT_EQ(am.tool_calls[0].id, "call_1");
    EXPECT_EQ(am.tool_calls[0].name, "get_current_time");
    EXPECT_EQ(am.tool_calls[0].arguments, "{}");
}

TEST(Lab02ChatResponse, IgnoresUnknownFields) {
    // The fixture contains "object" and "created" which our types don't
    // model. from_json must silently ignore them, not throw.
    json j = json::parse(kTextResponse);
    EXPECT_NO_THROW(j.get<ChatResponse>());
}
```

### lab02 CMakeLists.txt 骨架（用户填）

```cmake
# Lab 2 — chat completion 完整封装。
#
# TODO(lab02): 完成本 lab 的构建脚本。
#
# 需要做的事：
#   1. 用 cppagents_add_gtest(...) 注册两个测试可执行文件：
#        lab02_chat_request_test   <- SOURCES tests/chat_request_test.cpp
#        lab02_chat_response_test  <- SOURCES tests/chat_response_test.cpp
#      两个都 LINKS cppagents_common
#
# 注意：本 lab 不需要自己 add_library —— 类型本身住在 common/。
```

- [ ] **Step 6.1：用户填 lab02/CMakeLists.txt**

- [ ] **Step 6.2：提交**（连同测试一起）

```bash
git add labs/lab02_chat_envelope
git commit -m "feat(lab02): add chat envelope tests with inline DeepSeek fixtures"
```

---

## Task 7：顶层 CMake 加 lab02 + 跑全量测试 + 更新顶层 README

**Files:**
- Modify: `CMakeLists.txt`
- Modify: `README.md`

- [ ] **Step 7.1：顶层 ALL_LABS 加 lab02**

把：
```cmake
set(ALL_LABS lab00_skeleton lab01_message_variant)
```
改成：
```cmake
set(ALL_LABS lab00_skeleton lab01_message_variant lab02_chat_envelope)
```

- [ ] **Step 7.2：跑全量测试**

```bash
rm -rf build
./scripts/run_all_tests.sh
```

期望：`100% tests passed`，共 **5** 个测试可执行文件通过：
- `lab00_hello_test`
- `lab01_message_test`
- `lab01_message_json_test`
- `lab02_chat_request_test`
- `lab02_chat_response_test`

- [ ] **Step 7.3：更新顶层 README**

把 Lab 索引表加一行：

```markdown
| [Lab 2](labs/lab02_chat_envelope/README.md) | JSON 与 chat completion 完整封装 | ✅ |
```

- [ ] **Step 7.4：提交**

```bash
git add CMakeLists.txt README.md
git commit -m "docs/build: enable lab02 in top-level, update README"
```

---

## 验收标准（Lab 2 完成的判定）

- [ ] `common/` 目录存在，包含 graduated Message types + new chat types
- [ ] `labs/lab01_message_variant/include` 与 `src` 已删除；`tests/` 仍存在并指向 `cppagents::`
- [ ] `cmake -B build -S .` 干净 configure
- [ ] `./scripts/run_all_tests.sh` 报告 `100% tests passed, 0 tests failed out of 5`
- [ ] `lab02_chat_request_test` 覆盖：最小请求、optional 字段、round-trip
- [ ] `lab02_chat_response_test` 覆盖：纯文本响应解析、tool_call 响应解析、未知字段被忽略
- [ ] git log 有 5 个聚焦 commit（README / 毕业 / 顶层 wire / 新类型 / lab02）

---

## 自检记录

- **Spec 覆盖**：spec Lab 2 的 C++ 点（ADL 注入 to_json/from_json、`std::string_view`——前者全覆盖；string_view 在 Lab 1 已重点讲过，本 lab 在 README 提及但不再展开）；spec 的"完整请求体"与"解析响应体（含 tool_calls 字段）"由 ChatRequest / ChatResponse + fixture 测试覆盖。
- **与 Lab 4 的边界**：本 lab 不引入 ChatRequest::tools 字段，留给 Lab 4 与 Tool 类型一起设计。
- **类型一致性**：`ChatRequest`、`ChatResponse`、`Choice`、`Usage`、`Message`、`Role` 等符号在 chat.hpp、chat_json.cpp、测试三处一致；命名空间在毕业后统一为 `cppagents`。
- **已知风险**：
  - 毕业重构需要重新 configure（`rm -rf build`）才能让 CMake 重新生成依赖，Task 4 已包含该步骤。
  - `nlohmann::json` 对 `std::optional` 的内建支持需要 `#define JSON_USE_IMPLICIT_CONVERSIONS 1` 等开关——我们**没有**依赖这个，所有 optional 都手写 has_value 分支，最稳。
  - C++ raw string literal `R"json(...)json"` 跨平台一致；用 `json` 当分隔符避免和 JSON 内的 `)` 冲突。

---

## 附录 A：`labs/lab02_chat_envelope/README.md` 全文

> Task 1.1 写入的内容。

````markdown
# Lab 2 —— JSON 与 chat completion 完整封装

本 lab 做两件事：

1. **毕业 Lab 1 的代码**——把 `cppagents::lab01::` 收敛到 `cppagents::`，物理位置从 `labs/lab01_message_variant/` 搬到 `common/`。这是 cppagents 项目的"毕业机制"首次落地，之后每个稳定下来的 lab 都会经历类似过程。
2. **在 Message 之上盖请求/响应封装**——`ChatRequest`、`ChatResponse`、`Choice`、`Usage`，并实现完整 JSON 序列化。完成后你就能"组装一次 chat 请求 → 解析一次响应"，距离真正打 DeepSeek API 只差一个 HTTP 客户端（Lab 3）。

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

已替你写好、**不用改**的部分：所有头文件、所有测试、本引导文档。`common/` 里搬过来的 Message 代码也由我重命名好，你可以 review。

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
- [nlohmann/json: STL containers](https://json.nlohmann.me/features/arbitrary_types/#how-can-i-convert-stdjsonjson-to-stdvector) —— 容器自动支持
- [CMake: target_include_directories](https://cmake.org/cmake/help/latest/command/target_include_directories.html) —— PUBLIC / PRIVATE / INTERFACE 三者区别
- [cppreference: raw string literals](https://en.cppreference.com/w/cpp/language/string_literal)

---

## 毕业到 `common/`

`chat.hpp` / `chat_json.hpp` 与其实现**本 lab 直接落在 common/**，因为它们注定要被 Lab 3+ 复用——没必要先放 `lab02` 再搬一次。

后续 lab 的"毕业"模式照此办理：稳定的 API 直接住在 `common/`，lab 目录只放教学用的测试与引导文档。

**下一站：** Lab 3 —— HTTP 客户端与一次性 API 调用（libcurl，第一次真正打通 DeepSeek）。
````
