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

按 [`docs/superpowers/plans/2026-05-21-lab01-message-variant.md`](../../docs/superpowers/plans/2026-05-21-lab01-message-variant.md) 执行。本 lab 的脚手架已经建好，你需要亲手完成的部分：

| 文件 | 你要做的 |
|---|---|
| `cmake/FetchJson.cmake` | 按 TODO 填写 nlohmann/json 的 FetchContent 拉取脚本 |
| `labs/lab01_message_variant/CMakeLists.txt` | 按 TODO 填写本 lab 的构建脚本 |
| 顶层 `CMakeLists.txt` | 按 plan Task 2 加两行：`include(FetchJson)` 和把 `lab01_message_variant` 加进 `ALL_LABS` |
| `src/message.cpp` | 实现 `role()` 和 `to_string(Role)` |
| `src/message_json.cpp` | 实现全部 `to_json` / `from_json` |

已经替你写好、**不用改**的部分：所有头文件（`include/`）、所有测试（`tests/`）、本引导文档。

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

`overload` 是什么？它把多个 lambda 用多继承拼成一个可调用对象（见 `include/cppagents/lab01/overload.hpp`，已替你写好）：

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
nlohmann::json j = tc;            // 调用 to_json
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

先按 plan Task 2 改好顶层 `CMakeLists.txt`，再：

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

## 毕业到 `common/` ✅

**已在 Lab 2 完成。** `message.hpp`、`message_json.hpp`、`overload.hpp` 及其实现现在住在 `common/include/cppagents/` 与 `common/src/`，命名空间是 `cppagents::`（不再带 `lab01`）。

本目录现在是 **tests-only**：保留两个测试文件作为毕业后代码的回归校验，`include/` 与 `src/` 已删除。`CMakeLists.txt` 不再 build library，只注册测试并 link `cppagents_common`。

**下一站：** Lab 2 —— JSON 与 nlohmann/json（完整的 chat completion 请求/响应封装）。
