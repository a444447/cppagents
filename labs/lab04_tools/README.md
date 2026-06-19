# Lab 4 —— 工具定义与 JSON Schema

本 lab 做四件事：

1. **设计 `Tool` / `ToolSchema` / `ToolRegistry` 三件套**：让 agent 能在请求里声明工具、在收到 `tool_calls` 时按名字派发到 C++ 函数。
2. **写一个有内容的 `std::function` 类型擦除**：registry 对外提供 typed `register_tool<Args>(...)`，内部统一存 `std::function<Result<string>(const json&)>`。`if constexpr` 在这里**是真有 if-else 含义**：Args 是 `json` 就直接调，否则 `args.get<Args>()` 先转换。
3. **实现两个内置工具**：`read_file`（用 `std::filesystem`）+ `echo`（最简，凑齐 registry 的"未知工具 / 缺参"测试分支）。
4. **给 `ChatRequest` 加 `tools` 字段**：lab02 plan 故意延期到本 lab，现在补上。

---

## 学习目标

**C++（实用优先，不炫技）：**
- `std::function<R(Args...)>` 作为类型擦除的标准方案
- `if constexpr` 简单分支（**有真实 if-else 含义才用**）
- `std::map` vs `std::unordered_map` 的取舍（小数据量、需要稳定序列化输出 → map）
- `std::filesystem`：`exists` / `is_regular_file` / `path` 与 `ifstream` 配合
- 模板函数体住在头文件里的约束 + capture-by-value 移动语义

**Agent：**
- OpenAI-compatible tools schema 的形状：`{"type":"function", "function":{name,description,parameters}}`
- JSON Schema 的最小可用子集（`object` + 几种 primitive + `required`）—— 真实场景里 90% 工具用不到 array/enum
- tool dispatch loop 的入口：`dispatch(name, args_json) → Result<string>`
- 为什么 `ChatRequest::tools` 是 optional（不带工具调用的请求是大多数）

**项目工程：**
- 头文件骨架化（lab04 起新规则）：public API 锁住测试契约，内部留给你设计
- 模板体在头文件里 → 每个 TU instantiation 的成本 / 隔离收益取舍
- spec § 6 "C++ 实用主义"：选 feature 是为了写更好的代码，不是为了演特性

---

## 背景知识

### 类型擦除为什么需要

一个工具调用最自然的 C++ 写法：

```cpp
struct ReadFileArgs { std::string path; };
Result<std::string> read_file(const ReadFileArgs& a) { ... }
```

但 registry 要存"任意类型签名的工具"，又要在运行时按名字派发 —— 编译期不知道 Args 是什么。

**解法：** registry 内部统一存一种"擦除了 Args"的回调：

```cpp
using Callback = std::function<Result<std::string>(const nlohmann::json&)>;
```

注册时由模板帮调用方做"typed → erased"的转换：

```cpp
template <typename Args>
void register_tool(ToolSchema s, std::function<Result<std::string>(const Args&)> f);
```

`if constexpr` 让转换有两条路：Args 是 `json` 就跳过 `args.get<Args>()`；否则调用 ADL `from_json`。

这套模式在工程里到处都是 —— 比如 `std::any`、ECS 框架的组件存储、各种 plugin 系统、protobuf MessageLite 的 dispatch。所以这一节不是为了"让你在 lab 里用一次 if constexpr"，而是教你**真实代码里类型擦除的最常见形态**。

### `std::filesystem` 的最小用法

```cpp
namespace fs = std::filesystem;

fs::path p{"/tmp/foo.txt"};
if (!fs::exists(p))            return error("not found");
if (!fs::is_regular_file(p))   return error("not a regular file");
std::ifstream f{p};
if (!f)                        return error("open failed");
```

`fs::path` 自动处理跨平台分隔符，`exists` / `is_regular_file` 是跨平台的 stat 包装。学这几个函数比记 POSIX `stat(2)` 实用得多 —— 现代 C++ 项目里几乎都用 filesystem。

### OpenAI tools schema 的形状

我们的 ToolSchema 序列化出来长这样：

```json
{
  "type": "function",
  "function": {
    "name": "read_file",
    "description": "Read the contents of a text file from disk.",
    "parameters": {
      "type": "object",
      "properties": {
        "path": {"type": "string", "description": "absolute or relative file path"}
      },
      "required": ["path"]
    }
  }
}
```

这是 OpenAI / DeepSeek 共用的形状。我们的 ToolSchema 故意把"包了一层 `function`"的细节藏在 `to_json` 里，C++ 用户只看到平的 `name` / `description` / `properties` / `required`。

---

## 任务清单

按 [`docs/superpowers/plans/2026-06-19-lab04-tools.md`](../../docs/superpowers/plans/2026-06-19-lab04-tools.md) 执行。你要亲手写的：

| 文件 | 你做的 |
|---|---|
| `tool.hpp` 私有字段 | TODO-1：设计 Tool 内部怎么存 schema + callback |
| `tool_registry.hpp` 私有容器 + 模板体 | **lab04 主战场**。TODO-2 选容器，TODO-A 写 `register_tool` 模板体（capture / required 校验 / `if constexpr` 分支 / 存表）|
| `tool.cpp` / `tool_registry.cpp` | TODO-E / F：value 构造 + 字段 accessor + dispatch 三步 |
| `tool_json.cpp` | TODO-B/C/D：4 个 ADL hook，注意 OpenAI 的 `"type":"function"` 嵌套层 |
| `tools/read_file.cpp` | TODO-G/H/I：schema 构造 + filesystem 三步 + 注册 |
| `tools/echo.cpp` | TODO-J/K/L：schema + 一行 impl + 注册（用 `json` 走 if constexpr 的另一条路）|
| `chat_json.cpp` 改动 | TODO-M/N：to_json / from_json 各加一段处理 tools 字段 |
| `common/CMakeLists.txt` | 加 5 个新源文件 |
| `labs/lab04_tools/CMakeLists.txt` | 注册 4 个 gtest |
| 顶层 CMake + README | 启用 lab04 |

已写好不用改：4 个测试文件、`tool_json.hpp` / `tools/*.hpp` 头声明、本 README。

---

## C++ 提示

### 1. `if constexpr` 用在哪不算炫技

**好场景**（lab04 这里）：分支两边**不能编译同一份代码**。

```cpp
if constexpr (std::is_same_v<Args, nlohmann::json>) {
    return f(args);                  // f 接 const json&
} else {
    Args typed = args.get<Args>();   // 必须 Args 不是 json
    return f(typed);                 // f 接 const Args&
}
```

如果写成普通 `if`，两个分支都会 instantiate，`args.get<json>()` 在 Args=json 时也会 compile（它是合法的，但语义重复），更糟的是如果换个分支条件就可能 instantiate 不存在的代码导致编译失败。

**烂场景**：两个分支都能编译、性能也一样、纯粹用 `if constexpr` 装现代。**别这么干。**

### 2. lambda capture 与 move

```cpp
template <typename Args>
void register_tool(ToolSchema schema, std::function<Result<std::string>(const Args&)> fn) {
    auto erased = [s = schema, f = std::move(fn)]
                  (const nlohmann::json& args) -> Result<std::string> {
        // 这里 s 是 const&（默认 capture by value 不 mutable）
        // 但我们只读 s.required，不 mutate，所以 const& 完全够。
    };
}
```

`[s = std::move(schema)]` 是 C++14 的 init-capture，把 move 到 lambda 内部一个新 member。如果不写 `=` init-capture，`schema` 只能被 copy 进 lambda。

**注意**：本 lab 推荐 `[s = schema, ...]` 不写 `std::move(schema)`，因为后面把 `std::move(schema)` 用在 `tools_.emplace(schema.name, Tool{std::move(schema), ...})` 上 —— 一个变量不能被 move 两次。

### 3. 模板体放头文件里 vs `.cpp` 里

- **必须放头文件**：模板函数 / 模板类的成员模板。
- 因为编译器需要在每个调用点看到完整定义才能 instantiate 给具体 `Args`。
- 代价：每个 include `tool_registry.hpp` 的 TU 都会重新 parse 模板体。代价对小项目是零。
- 大项目里的标准化解决方案：extern template + explicit instantiation。我们用不到。

### 4. `std::map` vs `std::unordered_map`

| | `std::map` | `std::unordered_map` |
|---|---|---|
| 查找 | O(log n) | 平均 O(1) |
| 内存 | 红黑树节点开销 | 桶 + 链表 / open addressing 开销 |
| 迭代顺序 | key 升序，稳定 | 实现定义，不稳定 |

对 lab04 的 `ToolRegistry`（个位数 tool）：性能没差。但**`std::map` 的稳定迭代顺序让 `list_schemas()` 返回顺序可预测**，调试和测试好读。推荐 `std::map`。

### 5. `std::filesystem` 与 ifstream 的衔接

```cpp
std::filesystem::path p{path_string};
std::ifstream f{p};         // ifstream 接受 fs::path（C++17 起）
if (!f) return error;
std::ostringstream ss;
ss << f.rdbuf();            // 读整个 stream 进 string 的标准 idiom
return ss.str();
```

---

## 如何验证

```bash
# 全量
./scripts/run_all_tests.sh

# 只 lab04
./scripts/run_all_tests.sh lab04
```

**期望：** ≥ 12 个测试 100% 通过（lab03 e2e 缺 key 时 SKIPPED 也计为 pass）。

---

## 延伸阅读

- [cppreference: `std::function`](https://en.cppreference.com/w/cpp/utility/functional/function)
- [cppreference: `if constexpr`](https://en.cppreference.com/w/cpp/language/if#Constexpr_if)
- [cppreference: `std::filesystem`](https://en.cppreference.com/w/cpp/filesystem)
- [OpenAI: function calling](https://platform.openai.com/docs/guides/function-calling)
- [DeepSeek: function calling](https://api-docs.deepseek.com/zh-cn/guides/function_calling)
- [Sean Parent — "inheritance is the base class of evil"](https://www.youtube.com/watch?v=bIhUE5uUFOA)（类型擦除的经典演讲）

---

## 毕业到 `common/`

`Tool` / `ToolRegistry` / `ToolSchema` / `read_file` / `echo` 直接落 `common/`，因为 **Lab 5** 立刻要用：单轮工具调用的 agent loop 会构造 ChatRequest（带 tools 字段）、收响应、用 ToolRegistry 派发 tool_call、再发回去。

**下一站：** Lab 5 —— 单轮工具调用（user → tool_call → tool_result → final answer 的完整流程）。
