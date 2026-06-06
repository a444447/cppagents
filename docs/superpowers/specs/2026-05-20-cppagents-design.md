# cppagents 设计文档

**日期：** 2026-05-20
**状态：** Approved (brainstorming 完成，待进入实现计划)

---

## 1. 项目目标

构建一个渐进式 lab 形式的学习项目，**同时达成两个目标**：

1. **学习现代 agent 的运行机制**：消息模型、工具调用、agent loop、流式输出、子 agent 等。
2. **学习现代 C++（C++20）**：作为即将入职阿里淘天 C++ 音视频岗位的校招学生，巩固现代语法（`std::variant` / `std::optional` / 协程 / `std::format` / RAII / 模板等）。

终点形态（MVP）：一个能在终端跑的 CLI agent（类似 mini Claude Code），支持多轮对话、工具调用、流式输出。完成 MVP 后按兴趣解锁扩展 lab（并行工具、web search、sub-agent、音视频工具集等）。

---

## 2. 技术栈

| 项 | 选择 | 理由 |
|---|---|---|
| C++ 标准 | **C++20** | 协程、`std::format`、concepts、ranges |
| 构建系统 | **CMake ≥ 3.20 + FetchContent** | 对口阿里/音视频生态（FFmpeg、WebRTC、OBS 均用 CMake） |
| 编译器 | clang ≥ 15 / gcc ≥ 12（macOS 上推荐装 LLVM clang 以获得完整协程支持） | — |
| 单元测试 | **GoogleTest**（FetchContent 拉取） | 业界标准 |
| 端到端测试 | **Python pytest** | 灵活，便于断言 agent 行为 |
| JSON | **nlohmann/json** | 事实标准、header-only |
| HTTP | **libcurl** | 用户希望练习 RAII 包装 C 接口 |
| LLM 服务 | **DeepSeek API**（OpenAI-compatible，`base_url` 模式） | 价格友好、协议通用 |

---

## 3. 仓库结构

```
cppagents/
├── CMakeLists.txt              # 顶层，可按 lab 选择性 add_subdirectory
├── README.md
├── .env.example                # API key 模板
├── .gitignore                  # 屏蔽 .env、build/、third_party/
├── docs/
│   └── superpowers/specs/
│       └── 2026-05-20-cppagents-design.md
├── cmake/                      # 共享 CMake 模块（FetchContent helpers）
├── common/                     # 跨 lab 复用代码，由前期 lab 毕业的稳定接口沉淀
│   ├── include/cppagents/
│   └── src/
├── labs/
│   ├── lab00_skeleton/
│   │   ├── README.md           # 引导文档（中文）
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   ├── src/
│   │   ├── tests/              # gtest 单元测试（给定，不允许修改）
│   │   └── e2e/                # Python 端到端脚本（如适用）
│   ├── lab01_message_variant/
│   ├── lab02_json/
│   ├── lab03_http_client/
│   ├── lab04_tools/
│   ├── lab05_single_tool_call/
│   ├── lab06_agent_loop/
│   ├── lab07_streaming/
│   └── lab08_cli/
└── scripts/
    ├── run_all_tests.sh
    └── e2e_helpers.py
```

### 关键约定

- **每个 lab 独立可构建可测试**：例如 `cmake -B build -DCPPAGENTS_LAB=lab03 && cmake --build build && ctest --test-dir build`。
- **后期 lab 复用前期 lab 的产物**：通过 `common/` 库。前期 lab 完成并通过测试后，把稳定接口"毕业"到 `common/`，避免重复实现。
- **测试不可修改**：每个 lab 的 `tests/` 目录是验证标尺，学习者只改 `include/`、`src/`。
- **e2e 优雅 skip**：缺 `DEEPSEEK_API_KEY` 时端到端测试自动跳过，CI 友好。

---

## 4. Lab 拆分

### 前期：基础设施 & 现代 C++ 语法（每个 1–3 天）

| Lab | 主题 | C++ 学习点 | Agent 学习点 | 测试形式 |
|---|---|---|---|---|
| **Lab 0** | 项目骨架与 CMake | CMake 基础、FetchContent | — | 单元测试 self-test 跑绿 |
| **Lab 1** | 消息类型与 `std::variant` | `std::variant` + `std::visit`、`std::optional`、强类型 enum、结构化绑定 | 四种角色消息（system/user/assistant/tool）、tool_call 是 assistant 消息的一部分 | gtest：构造、序列化、round-trip |
| **Lab 2** | JSON 与 nlohmann/json | ADL 注入 `to_json`/`from_json`、`std::string_view` | OpenAI-compatible chat completion 请求/响应 schema | gtest：用真实 DeepSeek 返回样例（离线 fixture） |
| **Lab 3** | HTTP 客户端与一次性 API 调用 | RAII、`std::unique_ptr` 管理 curl handle、`std::variant<T, Error>` 表达错误 | DeepSeek base_url 模式、API key 管理、超时/重试 | gtest mock HTTP + e2e 真实调用 |
| **Lab 4** | 工具定义与 JSON Schema | 类型擦除（`std::function` + variant）、`if constexpr`、`std::filesystem` | tools schema、tool registry、参数验证 | gtest：schema 序列化、参数解析、未知工具报错 |

### 后期：Agent 行为（每个 3–7 天）

| Lab | 主题 | C++ 学习点 | Agent 学习点 | 测试形式 |
|---|---|---|---|---|
| **Lab 5** | 单轮工具调用 | 状态机、lambda 作回调 | 完整的 user → tool_call → tool_result → 最终回答流程 | e2e：问"读 README 并总结"，断言 tool_call 发生 |
| **Lab 6** | 多轮 Agent Loop | `std::chrono` 预算控制、move semantics | agent loop、终止条件（max_iter / budget / stop） | e2e：需要多次工具调用的任务 |
| **Lab 7** | 流式输出（SSE） | **协程**（`co_await`/`co_yield`） | SSE 解析、流式 token 显示、流式 tool_call 拼装 | gtest（SSE 解析器）+ e2e（流式跑通） |
| **Lab 8** | CLI 完整体（**MVP 终点**） | `std::format`、命令行参数解析、终端颜色 | 用户交互循环、`/clear` `/history` 等元命令 | e2e：脚本喂多轮输入 |

### 可选扩展（按兴趣解锁）

- **Lab 9** — 并行工具调用（`std::async` / 线程池）
- **Lab 10** — Web Search 工具（Tavily / Brave Search）
- **Lab 11** — Sub-agent（agent-as-tool）
- **Lab 12** — 持久化与记忆（SQLite + 简单 embedding）
- **Lab 13** — 音视频工具集（FFmpeg / ffprobe 包装，对口未来岗位）

---

## 5. Lab 引导文档结构

每个 `labs/labXX_*/README.md` 包含固定段落：

1. **学习目标**：C++ 学习点 + Agent 学习点（bullet list）
2. **背景知识**：必要的概念铺垫
3. **任务清单**：要实现哪些接口，对应到具体头文件
4. **C++ 新特性提示**：推荐使用的现代语法，配最小示例
5. **如何验证**：怎么跑测试、期望看到什么
6. **延伸阅读**：cppreference、DeepSeek 文档段落、相关博客

---

## 6. 横切设计决策

### 错误处理风格

- **库内部不抛异常用于控制流**：用 `std::variant<T, Error>` 或自定义 `Result<T>` 表达预期错误（网络失败、解析失败、API 错误）。
- **程序员错误**（断言失败、空指针）可以抛或 `std::abort`。
- 这个风格本身就顺便练 `std::variant` + `std::visit`。

### API Key 管理

- 从环境变量 `DEEPSEEK_API_KEY` 读取。
- 永远不进仓库；`.env.example` 给模板；`.gitignore` 屏蔽 `.env`。
- 单元测试用离线 fixture，不依赖网络；e2e 测试在缺 key 时优雅 skip。

### 文档语言

- **Lab 引导文档：中文**
- **代码注释、标识符：英文**（业界惯例，便于以后看英文资料）
- **Spec 文档：中文**

### "毕业"机制

前期 lab 完成且测试通过后，将其稳定接口（头文件 + 实现）"毕业"到 `common/` 下，后期 lab 通过 `target_link_libraries(... cppagents::common)` 复用。这样避免：

- 后期 lab 复制粘贴前期代码
- 学习者反复维护多份相同接口

每个 lab README 会说明"本 lab 完成后哪些接口会毕业到 common/"。

### Lab 交付方式（"动手学习"原则）

每个 lab 的 plan 获批后，把它**交付成可直接上手做的练习**。每一份交付物的状态：

| 产物 | 交付状态 |
|---|---|
| `labs/labXX/README.md` 引导文档 | 写完整；含展开的 gtest 与 C++ 语法教学注释 |
| `labs/labXX/CMakeLists.txt` 及相关 `.cmake` | 骨架 + TODO 注释，由用户练习填写 |
| `labs/labXX/tests/` 测试文件 | 写完整（是验证标尺，也是公共符号的契约，用户不修改） |
| `include/` 头文件 | **Lab 1–3**：写完整声明 + 文档注释。<br/>**Lab 4 起**：给结构骨架 + TODO 提示，关键签名部分给定（让 `tests/` 能引用得到），次要成员/helper 由用户补完。plan 附录留一份参考完整实现。 |
| `src/` 实现文件 | 函数签名骨架 + TODO 注释，**函数体留空给用户写**。plan 文档保留完整参考实现供卡住时对照。 |
| demo / CLI 入口的 `main` | stub + TODO，不是脚手架 |
| 顶层 `CMakeLists.txt` 的 `ALL_LABS` / 顶层 `README.md` 索引 | 由用户改，不要替他改 |

**触发时机**：plan 获批之后，不是写 plan 时。

**留给用户的工作量随 lab 难度递增**。至少应包含：2 个有实质算法/资源管理逻辑的 `.cpp` TODO + demo `main` + CMake 工程决策（`find_package` 位置、target 配置、e2e 注册）+ 头文件设计空间（lab04 起）。

**Plan 文档结构**：plan 自身**始终包含完整参考实现**（plan 是教学资料 + 未来 reviewer 的核对依据）；落到仓库的文件按上表 stub 化。

**写 plan 时**："写引导文档"作为早期 Task（1 或 2），引导内容展开讲该 lab 用到的 gtest 写法和值得关注的现代 C++ 语法，不只罗列特性名。

---

## 7. 不在本设计范围内的事项（YAGNI）

- 跨平台到 Windows（macOS / Linux 优先即可，Windows 后续如有需要再补）
- GUI / Web 前端（MVP 是 CLI）
- 多 LLM provider 抽象（先专注 DeepSeek，后续如需再加一层 provider 接口）
- 生产级可观测性（结构化日志、metrics）— lab 阶段简单 stderr 日志即可
- Docker 化 — 本地构建优先

---

## 8. 成功标准

- **每个 lab**：`ctest` 全绿 + e2e 脚本通过（如适用）。
- **MVP（Lab 0–8 完成）**：能交互式跑 `./cppagent`，提出"读 README 然后告诉我项目目标"这类问题，agent 自动调用 `read_file` 工具并给出基于文件内容的回答，流式显示输出。
- **学习成果**：在每个 lab README 的"C++ 新特性提示"清单上，学习者能复述每个特性的用途和典型用法。

---

## 9. 下一步

进入 `writing-plans` skill，把 Lab 0 拆成可执行的实现计划（细化到文件、接口、测试用例级别）。后续 lab 在前一个完成后再单独写实现计划，避免一次性铺太多。
