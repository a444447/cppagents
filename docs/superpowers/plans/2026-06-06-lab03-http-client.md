# Lab 3 —— HTTP 客户端与 DeepSeek 一次性 API 调用 实现计划

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**目标：** 实现一个 RAII 包装的 libcurl HTTP 客户端，并在其上构建 DeepSeek 客户端，第一次真正打通 `POST /chat/completions`：传入 `ChatRequest` → 返回 `Result<ChatResponse>`（即 `std::variant<ChatResponse, Error>`）。

**架构：**
- `Result<T> = std::variant<T, Error>` 在 `common/` 沉淀，所有可能失败的领域操作都走它。
- `HttpClient` 是**接口**（abstract base），`CurlHttpClient` 是 libcurl 实现。这条接缝让 `DeepSeekClient` 的单元测试可以注入 `FakeHttpClient` —— 完全脱离网络。
- `CurlHttpClient` 用 `std::unique_ptr<CURL, ...>` 和自定义 RAII 包装管理 curl handle、`curl_slist*` 头列表、`CURLcode` 错误码。
- `DeepSeekClient` 不直接碰 curl —— 它只做"组装请求 JSON / 设置 Authorization / 解析响应 JSON"。这种关注点分离同样是 Lab 1/2 的 domain-vs-serialization 思路再来一次。

**Tech Stack：** C++20、libcurl（系统库，`find_package(CURL REQUIRED)`）、nlohmann/json（已在 common）、GoogleTest、Python `pytest`（e2e）。

---

## 设计说明

### 关于错误模型

spec § 6 已经定调：库内部用 `std::variant<T, Error>` 表达**预期错误**（网络失败、HTTP 非 2xx、JSON 解析失败、缺 API key）。**程序员错误**（断言失败、空指针）可以抛或 `std::abort`。

我们把 variant 包成模板别名 `Result<T>`，并提供 `is_ok` / `get_value` / `get_error` 三个小 helper —— 它们都用 `std::holds_alternative` / `std::get` 实现，纯一行函数，但能让调用方读起来像在用一个真正的 Result 类型。这一步**故意不**自己写一个完整的 `Result` 类（带 `unwrap` / `map` / `and_then`） —— YAGNI，未来需要再升级。

`Error` 是一个朴素 struct：`message` + `category`（枚举字符串 `"network"` / `"http"` / `"parse"` / `"config"`） + 可选 `http_status`。开放扩展，向后兼容简单。

### 关于 HttpClient 的接缝

定义 `class HttpClient { virtual Result<HttpResponse> send(const HttpRequest&) = 0; };`，然后：

- `CurlHttpClient : public HttpClient` —— 生产实现。
- `FakeHttpClient : public HttpClient` —— 测试用：把预设的响应队列回放出来，并把收到的请求记录下来供断言。

这是 **dependency inversion** 的最小实践 —— 高层模块（`DeepSeekClient`）依赖抽象（`HttpClient`），不依赖具体的 curl。测试就此从"必须连 DeepSeek"降级到"纯内存"。

### 关于 libcurl 的引入方式

- **`find_package(CURL REQUIRED)`**：macOS 自带 libcurl，Linux 通过包管理安装。**不用 FetchContent 拉源码** —— curl 是 C 库，源码编译路径复杂、跨平台坑多。
- macOS 上系统的 libcurl 可能略旧（10.0 也够用），如果将来需要更新版本再说。

### 关于超时与重试

- **超时**：本 lab 实现 —— `HttpRequest::timeout_ms` 字段，映射到 `CURLOPT_TIMEOUT_MS`。
- **重试**：**本 lab 不做** —— 简单 retry 逻辑（比如 5xx 重试 N 次）放到后面 lab 4/5 真正需要时再加。YAGNI。

### 关于 e2e 测试

- gtest 单元测试**不接网络** —— 只用 `FakeHttpClient` 覆盖 `DeepSeekClient` 的逻辑，以及一个独立的 `Result<T>` 行为测试。
- Python `pytest` 跑 e2e —— 构造一个 `lab03_chat_demo` 可执行文件（简单 CLI：从 stdin 读问题，打印 assistant 回复），脚本 invoke 它并断言输出非空 + 退出码 0。缺 `DEEPSEEK_API_KEY` 时优雅 skip。

### 关于"住在哪儿"

`Result` / `Error` / `HttpClient` 接口 / `CurlHttpClient` / `DeepSeekClient` **直接落 common/** —— 它们注定被 Lab 4+ 复用，没必要先放 `lab03/` 再搬一次（与 Lab 2 的 `chat.hpp` 处理一致）。

---

## 文件结构

```
cppagents/
├── CMakeLists.txt                          # 修改：ALL_LABS 加 lab03_http_client
├── README.md                                # 修改：Lab 索引加一行
├── common/
│   ├── CMakeLists.txt                       # 修改 —— 用户：find_package(CURL) + 新源文件
│   ├── include/cppagents/
│   │   ├── result.hpp                       # 新增 —— 完整（我写）
│   │   ├── http.hpp                         # 新增 —— 完整（我写）
│   │   ├── http_curl.hpp                    # 新增 —— 完整声明（我写）
│   │   └── deepseek.hpp                     # 新增 —— 完整声明（我写）
│   └── src/
│       ├── http_curl.cpp                    # 新增 —— 用户写（骨架 + TODO）
│       └── deepseek.cpp                     # 新增 —— 用户写（骨架 + TODO）
├── labs/
│   └── lab03_http_client/                   # 新增
│       ├── README.md                        # 新增 —— 引导（我写）
│       ├── CMakeLists.txt                   # 新增 —— 用户写（骨架 + TODO）
│       ├── src/
│       │   └── chat_demo.cpp                # 新增 —— 用户写（骨架 + TODO，e2e 用）
│       ├── tests/
│       │   ├── fake_http_client.hpp         # 新增 —— 完整（我写）
│       │   ├── result_test.cpp              # 新增 —— 完整（我写）
│       │   └── deepseek_client_test.cpp     # 新增 —— 完整（我写）
│       └── e2e/
│           └── test_chat.py                 # 新增 —— 完整（我写）
└── .env.example                             # 新增（如不存在） —— 模板（我写）
```

**用户要亲手实现的部分（核心）：**
1. `common/src/http_curl.cpp` —— 6 个 TODO：curl handle RAII、curl_slist RAII、写回调、构建 easy options、`curl_easy_perform` + 错误映射、状态码读取。
2. `common/src/deepseek.cpp` —— 3 个 TODO：从环境变量构建 config、`chat()` 主流程（serialize → POST → check status → parse）、错误转换辅助。
3. `common/CMakeLists.txt` —— 加 `find_package(CURL REQUIRED)`、加新源文件、PUBLIC link `CURL::libcurl`。
4. `labs/lab03_http_client/CMakeLists.txt` —— 注册 2 个 gtest 测试 + 1 个 demo 可执行文件 + 1 个 python e2e test。
5. `labs/lab03_http_client/src/chat_demo.cpp` —— 30 行左右的小程序，读环境变量、读 stdin、调用 DeepSeek、打印回复。
6. 顶层 `CMakeLists.txt` 的 `ALL_LABS` + 顶层 `README.md` —— 加一行 lab 索引。

**我替你写好的部分（不用改）：** 4 个头文件、2 个 gtest 测试、`FakeHttpClient`、e2e python 脚本、lab03 README。

---

## Task 1：lab03 引导文档

**Files:**
- Create: `labs/lab03_http_client/README.md`

- [ ] **Step 1.1：写引导文档**

写入 `labs/lab03_http_client/README.md`（完整内容见本计划末尾"附录 A：lab03 README 全文"）。

- [ ] **Step 1.2：提交**

```bash
git add labs/lab03_http_client/README.md
git commit -m "docs(lab03): add lab guide for http client + deepseek"
```

---

## Task 2：在 common/ 加 Result<T> 与 Error

**Files:**
- Create: `common/include/cppagents/result.hpp`（完整，我写）

### result.hpp 完整内容（我写）

```cpp
#pragma once

#include <optional>
#include <string>
#include <variant>

namespace cppagents {

// Lightweight error type used across the codebase. Categories are open-
// vocabulary strings ("network" / "http" / "parse" / "config") because
// downstream code only needs equality comparisons.
struct Error {
    std::string message;
    std::string category;
    std::optional<int> http_status;
    bool operator==(const Error&) const = default;
};

// Result<T> models the spec's std::variant<T, Error> error-handling style.
// Use the free helpers below for readable call sites:
//
//   Result<HttpResponse> r = client.send(req);
//   if (!is_ok(r)) { handle(get_error(r)); return; }
//   const auto& resp = get_value(r);
template <typename T>
using Result = std::variant<T, Error>;

template <typename T>
bool is_ok(const Result<T>& r) {
    return std::holds_alternative<T>(r);
}

template <typename T>
const T& get_value(const Result<T>& r) {
    return std::get<T>(r);
}

template <typename T>
T& get_value(Result<T>& r) {
    return std::get<T>(r);
}

template <typename T>
const Error& get_error(const Result<T>& r) {
    return std::get<Error>(r);
}

}  // namespace cppagents
```

- [ ] **Step 2.1：创建 `common/include/cppagents/result.hpp`，粘贴上述内容**

- [ ] **Step 2.2：暂不提交，等 Task 3/4 一起 commit**

> 这一步不需要改 CMake —— 纯 header，跟着 `cppagents_common` 的 PUBLIC include dir 自动暴露。

---

## Task 3：HttpClient 接口 + HttpRequest / HttpResponse

**Files:**
- Create: `common/include/cppagents/http.hpp`（完整，我写）

### http.hpp 完整内容（我写）

```cpp
#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "cppagents/result.hpp"

namespace cppagents {

// One outbound HTTP request. Designed for JSON-over-HTTPS API calls;
// not a general-purpose HTTP client.
struct HttpRequest {
    std::string url;
    std::string method = "POST";                                  // "GET" / "POST" / ...
    std::vector<std::pair<std::string, std::string>> headers;     // e.g. {"Content-Type", "application/json"}
    std::string body;                                             // raw bytes; for JSON callers serialize first
    std::chrono::milliseconds timeout = std::chrono::seconds(60);
};

struct HttpResponse {
    int status = 0;       // HTTP status code, e.g. 200, 401, 500
    std::string body;     // raw response body
};

// Pure interface so unit tests can inject a fake. CurlHttpClient is the
// production implementation; tests use FakeHttpClient.
class HttpClient {
public:
    virtual ~HttpClient() = default;
    virtual Result<HttpResponse> send(const HttpRequest& req) = 0;
};

}  // namespace cppagents
```

- [ ] **Step 3.1：创建 `common/include/cppagents/http.hpp`，粘贴上述内容**

---

## Task 4：CurlHttpClient 头文件（声明）+ DeepSeekClient 头文件

**Files:**
- Create: `common/include/cppagents/http_curl.hpp`（完整，我写）
- Create: `common/include/cppagents/deepseek.hpp`（完整，我写）

### http_curl.hpp 完整内容（我写）

```cpp
#pragma once

#include <memory>

#include "cppagents/http.hpp"

namespace cppagents {

// libcurl-backed HTTP client. Each instance owns one CURL easy handle
// (lazy-init in the first send()) and reuses it for subsequent calls.
//
// Thread safety: NOT thread-safe. Construct one per thread, or guard
// externally.
class CurlHttpClient : public HttpClient {
public:
    CurlHttpClient();
    ~CurlHttpClient() override;

    CurlHttpClient(const CurlHttpClient&) = delete;
    CurlHttpClient& operator=(const CurlHttpClient&) = delete;

    Result<HttpResponse> send(const HttpRequest& req) override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;   // pImpl: keeps libcurl out of the public header
};

}  // namespace cppagents
```

### deepseek.hpp 完整内容（我写）

```cpp
#pragma once

#include <string>

#include "cppagents/chat.hpp"
#include "cppagents/http.hpp"
#include "cppagents/result.hpp"

namespace cppagents {

struct DeepSeekConfig {
    std::string api_key;
    std::string base_url = "https://api.deepseek.com";
    std::string default_model = "deepseek-chat";
};

// Read config from environment: DEEPSEEK_API_KEY (required),
// DEEPSEEK_BASE_URL (optional, defaults to https://api.deepseek.com),
// DEEPSEEK_MODEL (optional, defaults to "deepseek-chat").
//
// Returns Error{category="config"} if DEEPSEEK_API_KEY is missing/empty.
Result<DeepSeekConfig> deepseek_config_from_env();

// Thin wrapper that turns a ChatRequest into a /chat/completions HTTP call
// and parses the response back into a ChatResponse.
//
// The HttpClient is borrowed (not owned) so tests can pass a FakeHttpClient
// and production code passes a CurlHttpClient.
class DeepSeekClient {
public:
    DeepSeekClient(DeepSeekConfig cfg, HttpClient& http);

    // If req.model is empty, cfg.default_model is used.
    Result<ChatResponse> chat(const ChatRequest& req);

private:
    DeepSeekConfig cfg_;
    HttpClient& http_;
};

}  // namespace cppagents
```

- [ ] **Step 4.1：创建两个头文件，粘贴上述内容**

- [ ] **Step 4.2：提交头文件 + result.hpp + http.hpp**

```bash
git add common/include/cppagents/result.hpp \
        common/include/cppagents/http.hpp \
        common/include/cppagents/http_curl.hpp \
        common/include/cppagents/deepseek.hpp
git commit -m "feat(common): add Result<T>, HttpClient interface, DeepSeek client headers"
```

---

## Task 5：实现 CurlHttpClient（**用户主战场 1**）

**Files:**
- Create: `common/src/http_curl.cpp`（骨架 + TODO，用户填）

### http_curl.cpp 骨架（我建空骨架，用户填）

```cpp
#include "cppagents/http_curl.hpp"

#include <curl/curl.h>

#include <string>

namespace cppagents {

namespace {

// TODO(lab03-A): 给 CURL* 写一个自定义 deleter，使得可以放进 unique_ptr。
//   提示：deleter 是一个 callable，签名 void(CURL*)，调用 curl_easy_cleanup。
//   两种写法二选一：
//     (1) struct CurlDeleter { void operator()(CURL* h) const { curl_easy_cleanup(h); } };
//         using CurlHandle = std::unique_ptr<CURL, CurlDeleter>;
//     (2) using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;
//         构造时：CurlHandle h{curl_easy_init(), &curl_easy_cleanup};
//   推荐 (1)：deleter 是空对象，unique_ptr 不需要为函数指针多占 8 字节。

// TODO(lab03-B): 给 curl_slist* 写一个 RAII 包装。
//   它管理一个由 curl_slist_append 累积出来的 header 链表，析构时 curl_slist_free_all。
//   接口建议：
//     class CurlHeaderList {
//      public:
//       ~CurlHeaderList();   // free_all
//       void append(const std::string& header);  // "Key: Value" 形式
//       curl_slist* raw() { return list_; }
//      private:
//       curl_slist* list_ = nullptr;
//     };
//   注意 append 内部调用 curl_slist_append(list_, s.c_str()) 后要把返回值赋回 list_。

// TODO(lab03-C): 写 libcurl 的 write callback。
//   签名固定：size_t WriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata);
//   - 总字节数 = size * nmemb。
//   - userdata 是我们 setopt(CURLOPT_WRITEDATA, &string_buffer) 传进来的指针，cast 回 std::string*。
//   - 把 ptr 指向的 size*nmemb 字节 append 到那个 string。
//   - 返回值必须等于实际写入字节数，否则 libcurl 视为失败。

}  // namespace

struct CurlHttpClient::Impl {
    // TODO(lab03-D): 放一个 CurlHandle 字段（用上面 TODO-A 的 type alias）。
    //   构造函数里 curl_easy_init() 一次，复用。
};

CurlHttpClient::CurlHttpClient() : impl_(std::make_unique<Impl>()) {
    // TODO(lab03-D): 初始化 Impl::handle = CurlHandle{curl_easy_init()}；
    //   如果 init 返回 nullptr，目前先 std::abort（这是程序员错误 / OOM，spec § 6 允许）。
}

CurlHttpClient::~CurlHttpClient() = default;

Result<HttpResponse> CurlHttpClient::send(const HttpRequest& req) {
    // TODO(lab03-E): 设置 easy options（用 curl_easy_setopt）：
    //   - CURLOPT_URL                req.url.c_str()
    //   - CURLOPT_CUSTOMREQUEST      req.method.c_str()    (覆盖默认 GET)
    //   - CURLOPT_POSTFIELDS         req.body.c_str()
    //   - CURLOPT_POSTFIELDSIZE      static_cast<long>(req.body.size())
    //   - CURLOPT_TIMEOUT_MS         static_cast<long>(req.timeout.count())
    //   - CURLOPT_WRITEFUNCTION      &WriteCallback
    //   - CURLOPT_WRITEDATA          &response_body_string
    //   - CURLOPT_HTTPHEADER         header_list.raw()
    //   - CURLOPT_NOSIGNAL           1L      (避免在多线程环境下 SIGPIPE)
    //
    //   构建 header list：遍历 req.headers，每项格式化为 "Key: Value" 后 append。
    //
    // TODO(lab03-F): 执行请求 + 错误映射：
    //   CURLcode code = curl_easy_perform(handle);
    //   if (code != CURLE_OK) return Error{
    //       .message = curl_easy_strerror(code),
    //       .category = "network",
    //   };
    //
    //   读 HTTP 状态码：
    //     long status = 0;
    //     curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);
    //
    //   注意：HTTP 4xx/5xx 也算"请求成功"——curl_easy_perform 返回 OK，
    //   是否当作 Error 由上层（DeepSeekClient）决定。这一层只忠实回传 status + body。

    (void)req;
    return Error{"not implemented", "config", std::nullopt};
}

}  // namespace cppagents
```

- [ ] **Step 5.1：创建 `common/src/http_curl.cpp`，粘贴上述骨架**

- [ ] **Step 5.2：把 6 个 TODO 全部填完**

依次完成：
- **TODO-A** 自定义 deleter + `CurlHandle` 类型别名
- **TODO-B** `CurlHeaderList` RAII 包装
- **TODO-C** `WriteCallback`
- **TODO-D** `Impl` 字段 + 构造函数初始化
- **TODO-E** 在 `send()` 里 setopt 所有选项 + 构建 header list
- **TODO-F** `curl_easy_perform` + 错误映射 + 读 status

参考实现见本计划末尾"附录 B：http_curl.cpp 参考"。

> **建议：先全部填完再 build**。RAII 包装最好独立验证一下（写一个临时 main 在本地 cmake/build/<...> 跑一次，或直接靠 Task 6/7 的测试通过来验证）。

- [ ] **Step 5.3：暂不提交，等 Task 7 拿到 CMake 接上 libcurl 再一起构建确认**

---

## Task 6：实现 DeepSeekClient（**用户主战场 2**）

**Files:**
- Create: `common/src/deepseek.cpp`（骨架 + TODO，用户填）

### deepseek.cpp 骨架（我建空骨架，用户填）

```cpp
#include "cppagents/deepseek.hpp"

#include <cstdlib>     // std::getenv
#include <exception>

#include <nlohmann/json.hpp>

#include "cppagents/chat_json.hpp"

namespace cppagents {

Result<DeepSeekConfig> deepseek_config_from_env() {
    // TODO(lab03-G): 从环境变量构建 DeepSeekConfig。
    //   - 必有：DEEPSEEK_API_KEY，缺失或空串 → Error{category="config"}.
    //   - 可选：DEEPSEEK_BASE_URL（默认 https://api.deepseek.com）
    //   - 可选：DEEPSEEK_MODEL（默认 "deepseek-chat"）
    //
    //   提示：char* p = std::getenv("KEY");  if (p && *p) { ... }
    return Error{"not implemented", "config", std::nullopt};
}

DeepSeekClient::DeepSeekClient(DeepSeekConfig cfg, HttpClient& http)
    : cfg_(std::move(cfg)), http_(http) {}

Result<ChatResponse> DeepSeekClient::chat(const ChatRequest& req) {
    // TODO(lab03-H): 主流程，分四步：
    //
    //   (1) 准备请求体：
    //       ChatRequest body = req;
    //       if (body.model.empty()) body.model = cfg_.default_model;
    //       nlohmann::json j = body;       // 走 Lab 2 的 to_json
    //       std::string payload = j.dump();
    //
    //   (2) 组装 HttpRequest：
    //       HttpRequest hreq;
    //       hreq.url    = cfg_.base_url + "/chat/completions";
    //       hreq.method = "POST";
    //       hreq.body   = payload;
    //       hreq.headers.push_back({"Content-Type", "application/json"});
    //       hreq.headers.push_back({"Authorization", "Bearer " + cfg_.api_key});
    //
    //   (3) 发请求 + 处理传输层错误：
    //       auto raw = http_.send(hreq);
    //       if (!is_ok(raw)) return get_error(raw);  // 已是 Error，原样向上抛
    //       const HttpResponse& resp = get_value(raw);
    //
    //   (4) 处理 HTTP 状态 + 解析 JSON：
    //       if (resp.status < 200 || resp.status >= 300) {
    //           return Error{
    //               .message = "deepseek http " + std::to_string(resp.status) + ": " + resp.body,
    //               .category = "http",
    //               .http_status = resp.status,
    //           };
    //       }
    //       try {
    //           nlohmann::json rj = nlohmann::json::parse(resp.body);
    //           return rj.get<ChatResponse>();   // 走 Lab 2 的 from_json
    //       } catch (const std::exception& e) {
    //           return Error{
    //               .message = std::string("parse failed: ") + e.what(),
    //               .category = "parse",
    //           };
    //       }
    (void)req;
    return Error{"not implemented", "config", std::nullopt};
}

}  // namespace cppagents
```

- [ ] **Step 6.1：创建 `common/src/deepseek.cpp`，粘贴上述骨架，把两个 TODO 填完**

> 注：本文件 TODO 数量更少但**信息密度更高**。环境变量读取（G）和 chat 主流程（H）都涉及"在 variant 内分支"这种 modern C++ 常见的小决策点 —— 比如要不要写 helper、还是 inline 一坨 `if (!is_ok(...))`。两种都行，照自己口味来。

---

## Task 7：把 libcurl 接进 common 的 CMake（**用户主战场 3**）

**Files:**
- Modify: `common/CMakeLists.txt`

- [ ] **Step 7.1：在 `common/CMakeLists.txt` 里完成：**

1. 顶部加 `find_package(CURL REQUIRED)` —— macOS/Linux 系统都有，无需 FetchContent。
2. `add_library(cppagents_common ...)` 的源列表追加：
   - `src/http_curl.cpp`
   - `src/deepseek.cpp`
3. `target_link_libraries(cppagents_common PUBLIC ...)` 追加 `CURL::libcurl`。
   - **PUBLIC vs PRIVATE 思考题：** `http_curl.hpp` 用了 pImpl，**不 include `<curl/curl.h>`**；理论上 `CURL::libcurl` 可以 PRIVATE。这里为了简单先放 PUBLIC，下游不受影响。深入讨论留给 README。

- [ ] **Step 7.2：configure + build 验证编译通过**

```bash
rm -rf build
cmake -B build -S .
cmake --build build --target cppagents_common
```

期望：`cppagents_common` 链接通过、无警告。如果有 `undefined symbol` 多半是某个 TODO 没填。

- [ ] **Step 7.3：提交（Task 5/6/7 的代码合在一起 commit）**

```bash
git add common/src/http_curl.cpp common/src/deepseek.cpp common/CMakeLists.txt
git commit -m "feat(common): implement CurlHttpClient + DeepSeekClient over libcurl"
```

---

## Task 8：lab03 测试 + FakeHttpClient + CMake（**用户主战场 4**）

**Files:**
- Create: `labs/lab03_http_client/tests/fake_http_client.hpp`（完整，我写）
- Create: `labs/lab03_http_client/tests/result_test.cpp`（完整，我写）
- Create: `labs/lab03_http_client/tests/deepseek_client_test.cpp`（完整，我写）
- Create: `labs/lab03_http_client/CMakeLists.txt`（骨架，用户填）

### fake_http_client.hpp 完整内容（我写）

```cpp
#pragma once

#include <deque>
#include <vector>

#include "cppagents/http.hpp"

namespace cppagents::testing {

// Test double for HttpClient: records every request, returns pre-queued
// responses in FIFO order. Throws (test failure) if asked for a response
// when the queue is empty.
class FakeHttpClient : public HttpClient {
public:
    void enqueue(HttpResponse resp) { responses_.push_back(std::move(resp)); }
    void enqueue_error(Error err)   { responses_.push_back(std::move(err)); }

    const std::vector<HttpRequest>& requests() const { return requests_; }

    Result<HttpResponse> send(const HttpRequest& req) override {
        requests_.push_back(req);
        if (responses_.empty()) {
            return Error{"fake: response queue empty", "config", std::nullopt};
        }
        auto next = std::move(responses_.front());
        responses_.pop_front();
        return next;
    }

private:
    std::deque<Result<HttpResponse>> responses_;
    std::vector<HttpRequest> requests_;
};

}  // namespace cppagents::testing
```

### result_test.cpp 完整内容（我写）

```cpp
#include <gtest/gtest.h>

#include <string>

#include "cppagents/result.hpp"

using namespace cppagents;

TEST(Lab03Result, OkVariant) {
    Result<std::string> r = std::string{"hello"};
    ASSERT_TRUE(is_ok(r));
    EXPECT_EQ(get_value(r), "hello");
}

TEST(Lab03Result, ErrorVariant) {
    Result<std::string> r = Error{"boom", "network", std::nullopt};
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).message, "boom");
    EXPECT_EQ(get_error(r).category, "network");
    EXPECT_FALSE(get_error(r).http_status.has_value());
}

TEST(Lab03Result, ErrorWithStatus) {
    Result<int> r = Error{"server", "http", 500};
    ASSERT_FALSE(is_ok(r));
    ASSERT_TRUE(get_error(r).http_status.has_value());
    EXPECT_EQ(*get_error(r).http_status, 500);
}
```

### deepseek_client_test.cpp 完整内容（我写）

```cpp
#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <string>

#include "cppagents/chat.hpp"
#include "cppagents/deepseek.hpp"
#include "cppagents/result.hpp"

#include "fake_http_client.hpp"

using namespace cppagents;
using cppagents::testing::FakeHttpClient;
using nlohmann::json;

namespace {

constexpr const char* kTextResponse = R"json({
    "id": "chatcmpl-abc",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [{"index": 0, "message": {"role": "assistant", "content": "hi"}, "finish_reason": "stop"}],
    "usage": {"prompt_tokens": 1, "completion_tokens": 1, "total_tokens": 2}
})json";

DeepSeekConfig make_cfg() {
    return DeepSeekConfig{
        .api_key = "test-key",
        .base_url = "https://api.deepseek.test",
        .default_model = "deepseek-chat",
    };
}

ChatRequest make_minimal_req() {
    ChatRequest r;
    r.messages.push_back(UserMessage{"hi"});
    return r;
}

}  // namespace

TEST(Lab03DeepSeek, SendsAuthorizedJsonPost) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_TRUE(is_ok(r));

    ASSERT_EQ(fake.requests().size(), 1u);
    const auto& sent = fake.requests().front();
    EXPECT_EQ(sent.url, "https://api.deepseek.test/chat/completions");
    EXPECT_EQ(sent.method, "POST");

    bool saw_auth = false, saw_ct = false;
    for (const auto& [k, v] : sent.headers) {
        if (k == "Authorization" && v == "Bearer test-key") saw_auth = true;
        if (k == "Content-Type" && v == "application/json")  saw_ct  = true;
    }
    EXPECT_TRUE(saw_auth);
    EXPECT_TRUE(saw_ct);

    json body = json::parse(sent.body);
    EXPECT_EQ(body.at("model"), "deepseek-chat");
    EXPECT_EQ(body.at("messages").size(), 1u);
}

TEST(Lab03DeepSeek, DefaultsModelFromConfig) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekConfig cfg = make_cfg();
    cfg.default_model = "deepseek-reasoner";
    DeepSeekClient client{cfg, fake};

    ChatRequest req = make_minimal_req();
    req.model = "";  // explicitly blank
    auto r = client.chat(req);
    ASSERT_TRUE(is_ok(r));

    json body = json::parse(fake.requests().front().body);
    EXPECT_EQ(body.at("model"), "deepseek-reasoner");
}

TEST(Lab03DeepSeek, ParsesAssistantContent) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_TRUE(is_ok(r));

    const ChatResponse& resp = get_value(r);
    ASSERT_EQ(resp.choices.size(), 1u);
    const auto& am = std::get<AssistantMessage>(resp.choices[0].message);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "hi");
}

TEST(Lab03DeepSeek, MapsHttpErrorToErrorResult) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 401, .body = R"({"error":"bad key"})"});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "http");
    ASSERT_TRUE(get_error(r).http_status.has_value());
    EXPECT_EQ(*get_error(r).http_status, 401);
}

TEST(Lab03DeepSeek, PropagatesTransportError) {
    FakeHttpClient fake;
    fake.enqueue_error(Error{"dns failed", "network", std::nullopt});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "network");
}

TEST(Lab03DeepSeek, MapsParseErrorWhenBodyMalformed) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = "not json"});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "parse");
}
```

### lab03 CMakeLists.txt 骨架（用户填）

```cmake
# Lab 3 — HTTP 客户端 + DeepSeek 一次性 API 调用。
#
# TODO(lab03): 完成本文件。
#
# 需要做的事：
#
#   1. 注册两个 gtest 测试可执行文件（用 cppagents_add_gtest）：
#        lab03_result_test           SOURCES tests/result_test.cpp
#        lab03_deepseek_client_test  SOURCES tests/deepseek_client_test.cpp
#      两个都 LINKS cppagents_common
#
#      注意 tests/deepseek_client_test.cpp 用到 tests/fake_http_client.hpp，
#      需要让测试 target 看到 tests/ 目录。最简单的做法是：
#        target_include_directories(lab03_deepseek_client_test PRIVATE tests)
#      （cppagents_add_gtest 没有这个参数，自己 add 一行就行）
#
#   2. 注册一个普通可执行文件 chat_demo（e2e 用，源文件 src/chat_demo.cpp）：
#        add_executable(lab03_chat_demo src/chat_demo.cpp)
#        target_link_libraries(lab03_chat_demo PRIVATE cppagents_common)
#        target_compile_features(lab03_chat_demo PRIVATE cxx_std_20)
#
#   3. 注册 Python e2e 测试（用 add_test，让 ctest 也能跑）：
#        add_test(
#            NAME lab03_e2e
#            COMMAND ${Python3_EXECUTABLE} -m pytest -q
#                    ${CMAKE_CURRENT_SOURCE_DIR}/e2e/test_chat.py
#        )
#        set_tests_properties(lab03_e2e PROPERTIES
#            ENVIRONMENT "LAB03_CHAT_DEMO=$<TARGET_FILE:lab03_chat_demo>")
#
#      注意：Python3_EXECUTABLE 需要前面 find_package(Python3 REQUIRED) 一次，
#      建议把 find_package 放在本 CMakeLists 顶部（lab 局部足够）。
```

- [ ] **Step 8.1：创建 FakeHttpClient 与两个测试源**（粘贴上述完整内容）

- [ ] **Step 8.2：写 `labs/lab03_http_client/CMakeLists.txt`，按 TODO 完成**

- [ ] **Step 8.3：把 lab03 加进顶层 `ALL_LABS`**

修改 `CMakeLists.txt`：
```cmake
set(ALL_LABS lab00_skeleton lab01_message_variant lab02_chat_envelope lab03_http_client)
```

- [ ] **Step 8.4：configure + 跑 lab03 的 gtest（e2e 暂时会因为没 chat_demo 编不过；先只跑 gtest）**

```bash
rm -rf build
cmake -B build -S . -DCPPAGENTS_LAB=lab03
cmake --build build --target lab03_result_test lab03_deepseek_client_test
ctest --test-dir build --output-on-failure -R "lab03_(result|deepseek)"
```

期望：`lab03_result_test` (3) + `lab03_deepseek_client_test` (6) 全过。

- [ ] **Step 8.5：提交**

```bash
git add labs/lab03_http_client/tests labs/lab03_http_client/CMakeLists.txt CMakeLists.txt
git commit -m "feat(lab03): add gtest unit tests for Result + DeepSeekClient"
```

---

## Task 9：写 chat_demo（**用户主战场 5**） + e2e Python 测试

**Files:**
- Create: `labs/lab03_http_client/src/chat_demo.cpp`（骨架，用户填）
- Create: `labs/lab03_http_client/e2e/test_chat.py`（完整，我写）
- Create: `.env.example`（如不存在）

### chat_demo.cpp 骨架（用户填）

```cpp
// Tiny CLI: reads one user message from stdin, hits DeepSeek, prints the
// assistant's reply to stdout. Exits non-zero on any error.
//
// e2e/test_chat.py drives this binary.

#include <iostream>
#include <string>
#include <variant>

#include "cppagents/chat.hpp"
#include "cppagents/deepseek.hpp"
#include "cppagents/http_curl.hpp"
#include "cppagents/message.hpp"
#include "cppagents/result.hpp"

using namespace cppagents;

int main() {
    // TODO(lab03-I): 读 config + 构 client + 一次 chat。
    //
    //   (1) auto cfg_r = deepseek_config_from_env();
    //       if (!is_ok(cfg_r)) { std::cerr << get_error(cfg_r).message << "\n"; return 2; }
    //
    //   (2) 从 std::cin 读全部输入到一个 std::string user_input。
    //       简单办法：std::string line, buf; while (std::getline(std::cin, line)) buf += line + "\n";
    //
    //   (3) 构 ChatRequest：单条 UserMessage{user_input}；temperature 不填。
    //
    //   (4) CurlHttpClient http; DeepSeekClient client{get_value(cfg_r), http};
    //       auto resp_r = client.chat(req);
    //       if (!is_ok(resp_r)) { std::cerr << get_error(resp_r).message << "\n"; return 1; }
    //
    //   (5) 取 choices[0].message，断言是 AssistantMessage，打印它的 content（如果有）。
    //       提示：std::get<AssistantMessage>(...).content 是 std::optional<std::string>。
    return 0;
}
```

### e2e/test_chat.py 完整内容（我写）

```python
"""End-to-end smoke test: invoke lab03_chat_demo against the real DeepSeek API.

Skipped automatically when DEEPSEEK_API_KEY is not set, so CI without
secrets passes cleanly. The test binary path is passed in via the
LAB03_CHAT_DEMO env var (set by CMake/ctest).
"""
import os
import subprocess

import pytest


@pytest.mark.skipif(
    not os.environ.get("DEEPSEEK_API_KEY"),
    reason="DEEPSEEK_API_KEY not set; skipping live API test",
)
def test_chat_demo_returns_some_text():
    binary = os.environ.get("LAB03_CHAT_DEMO")
    assert binary, "LAB03_CHAT_DEMO env var must point at the built demo binary"

    proc = subprocess.run(
        [binary],
        input="Say the single word 'hello' and nothing else.\n",
        capture_output=True,
        text=True,
        timeout=60,
        env={**os.environ},
    )
    assert proc.returncode == 0, f"demo failed: stderr={proc.stderr!r}"
    assert proc.stdout.strip(), "expected non-empty assistant reply"
```

### .env.example（如不存在）

```bash
# Copy to .env (gitignored) and fill in your key:
#   cp .env.example .env
DEEPSEEK_API_KEY=sk-...
# Optional overrides:
# DEEPSEEK_BASE_URL=https://api.deepseek.com
# DEEPSEEK_MODEL=deepseek-chat
```

- [ ] **Step 9.1：创建三个文件**（粘贴上述内容，并完成 chat_demo.cpp 的 TODO-I）

- [ ] **Step 9.2：build chat_demo**

```bash
cmake --build build --target lab03_chat_demo
```

期望：编译通过。

- [ ] **Step 9.3：跑 e2e（有 key 时）**

```bash
# 没设过就 export 一下
export DEEPSEEK_API_KEY="sk-..."
ctest --test-dir build --output-on-failure -R lab03_e2e
```

期望（有 key）：1 个测试 pass，看到 `Say the single word 'hello'` 类输入的 assistant 回复。
期望（无 key）：测试 SKIPPED，ctest 仍报 100% pass。

- [ ] **Step 9.4：提交**

```bash
git add labs/lab03_http_client/src labs/lab03_http_client/e2e .env.example
git commit -m "feat(lab03): add chat_demo CLI + python e2e test"
```

---

## Task 10：顶层 README 索引 + 跑全量回归

**Files:**
- Modify: `README.md`

- [ ] **Step 10.1：跑全量测试**

```bash
rm -rf build
./scripts/run_all_tests.sh
```

期望：8 个测试（含 lab03 三个：result / deepseek / e2e，e2e 可能 SKIPPED），全部 pass。

- [ ] **Step 10.2：更新顶层 README**

把 Lab 索引表加一行：

```markdown
| [Lab 3](labs/lab03_http_client/README.md) | HTTP 客户端与 DeepSeek 一次性调用 | ✅ |
```

- [ ] **Step 10.3：提交**

```bash
git add README.md
git commit -m "docs: enable lab03 in top-level README"
```

---

## 验收标准（Lab 3 完成的判定）

- [ ] `common/include/cppagents/{result,http,http_curl,deepseek}.hpp` 四个头文件存在
- [ ] `common/src/{http_curl,deepseek}.cpp` 实现完成，链接 libcurl 成功
- [ ] `cmake -B build -S .` 干净 configure（系统需有 libcurl）
- [ ] `./scripts/run_all_tests.sh` 报告 `100% tests passed`，至少包含：
  - `lab00_hello_test`、`lab01_message_test`、`lab01_message_json_test`、`lab02_chat_request_test`、`lab02_chat_response_test`、`lab03_result_test`、`lab03_deepseek_client_test`、`lab03_e2e`（后者可 SKIPPED）
- [ ] `lab03_deepseek_client_test` 覆盖：请求头/体、默认 model、解析、HTTP 错误、传输错误、解析错误（6 个 case）
- [ ] 有 `DEEPSEEK_API_KEY` 时，`lab03_chat_demo` 能输出非空回复
- [ ] git log 有 5 个聚焦 commit（README / 头文件 / common 实现 / lab03 tests / lab03 demo + e2e）

---

## 自检记录

- **Spec 覆盖：** spec Lab 3 的 C++ 点（RAII / `std::unique_ptr` 管 curl handle / `std::variant<T, Error>`）全在 Task 5（CurlHandle + CurlHeaderList + WriteCallback）与 Task 2（Result/Error）；spec 的 Agent 点（DeepSeek base_url 模式 / API key 管理 / 超时）由 Task 6 + 7 + chat_demo 覆盖；spec 的"retry"故意延后，已在"设计说明"里说明。
- **测试形式：** spec 要求"gtest mock HTTP + e2e 真实调用"。我们把 mock 升级成接口接缝（FakeHttpClient），更贴近真实工程做法，gtest 完全离线；e2e 用 Python 触发真实调用，无 key 时优雅 skip。
- **类型一致性：** `Result<T>` / `Error` / `HttpRequest` / `HttpResponse` / `HttpClient` / `CurlHttpClient` / `DeepSeekConfig` / `DeepSeekClient` 在头文件、骨架、测试、demo 四处签名一致。
- **已知风险：**
  - macOS 系统 libcurl 可能没有 HTTP/2 支持 —— 不影响功能，DeepSeek 兼容 HTTP/1.1。
  - `Python3_EXECUTABLE` 需要在 lab03 CMakeLists 里 `find_package(Python3 REQUIRED)`；这是 lab 局部依赖，不向 common 渗透。

---

## 附录 A：`labs/lab03_http_client/README.md` 全文

> Task 1.1 写入的内容。

````markdown
# Lab 3 —— HTTP 客户端与 DeepSeek 一次性 API 调用

本 lab 做三件事：

1. **学会用 RAII 包装 C 接口**：libcurl 的 `CURL*` 和 `curl_slist*` 都是裸指针 + 配对的 cleanup 函数，是练手 `std::unique_ptr` + 自定义 deleter + 简单 RAII class 的经典对象。
2. **学会用 `std::variant<T, Error>` 做错误处理**：所有可能失败的领域操作返回 `Result<T>`，调用方用 `is_ok` / `get_value` / `get_error` 显式分支，**不抛异常**做控制流。
3. **第一次真正打通 DeepSeek `POST /chat/completions`**：把 Lab 2 的 `ChatRequest` 一路送上去，把响应解析成 `ChatResponse` 一路接回来。

---

## 学习目标

**C++：**
- `std::unique_ptr<T, Deleter>` 自定义 deleter
- 用一个轻量 RAII class 管资源（`curl_slist*`）
- pImpl 模式（`http_curl.hpp` 不 include `<curl/curl.h>`，保护下游编译时间）
- `std::variant<T, E>` 作为 Result 类型 + 自由函数 helper

**Agent：**
- OpenAI-compatible `base_url` 模式：DeepSeek 的请求路径就是 `${base_url}/chat/completions`
- API key 走 `Authorization: Bearer <key>` 头
- HTTP 状态码 4xx/5xx 不是 curl 错误 —— 上层逻辑要单独判断
- 环境变量读 secret：`DEEPSEEK_API_KEY`，永远不进仓库

**项目工程：**
- 接口与实现分离（`HttpClient` 抽象 + `CurlHttpClient` / `FakeHttpClient` 两个实现）
- gtest 离线 + Python e2e 在线的双层测试结构
- `find_package(CURL REQUIRED)` —— 系统库的标准接入方式

---

## 背景知识

### libcurl 的 "easy interface"

libcurl 有两套 API：easy（同步阻塞，本 lab 用）和 multi（异步）。easy 的核心三步：

```c
CURL* h = curl_easy_init();
curl_easy_setopt(h, CURLOPT_URL, "https://...");
// ... 更多 setopt
curl_easy_perform(h);   // 同步，阻塞到完成
curl_easy_cleanup(h);   // 释放
```

C 接口的痛点：
- 资源是裸指针，忘记 cleanup 就是泄漏 → 我们用 `unique_ptr<CURL, CurlDeleter>` 杜绝。
- HTTP 头是 `curl_slist*` 链表，构造用 `curl_slist_append`，释放用 `curl_slist_free_all` → 我们包一个 `CurlHeaderList`。
- 响应 body 通过 callback 回写到一个用户传入的 buffer → 我们用 `std::string` 当 buffer，写一个 `WriteCallback` 把字节 append 进去。

### `Result<T>` 与 spec 的"不抛异常"原则

`std::variant<T, Error>` 让"可能失败的返回值"在类型签名里就能看出来。调用方必须用 `std::holds_alternative` / `std::get` 显式分支，不会忘。

我们用一个模板别名 + 三个一行 helper 来包它：

```cpp
template <typename T>
using Result = std::variant<T, Error>;

bool is_ok(const Result<T>&);
const T& get_value(const Result<T>&);
const Error& get_error(const Result<T>&);
```

调用方就能写：

```cpp
auto r = client.chat(req);
if (!is_ok(r)) {
    log_error(get_error(r));
    return;
}
process(get_value(r));
```

读起来比 `std::get<0>(r)` / `std::holds_alternative<Error>(r)` 直接得多。

### DeepSeek API key

从环境变量 `DEEPSEEK_API_KEY` 读。把根目录的 `.env.example` 复制成 `.env`，填进去，然后：

```bash
set -a; source .env; set +a
```

或者把 export 写进 shell rc。**永远不要 commit `.env`**（已在 `.gitignore`）。

---

## 任务清单

按 [`docs/superpowers/plans/2026-06-06-lab03-http-client.md`](../../docs/superpowers/plans/2026-06-06-lab03-http-client.md) 执行。脚手架已建好，你要亲手完成的部分：

| 文件 | 你要做的 |
|---|---|
| `common/src/http_curl.cpp` | 6 个 TODO：CurlHandle / CurlHeaderList / WriteCallback / Impl / setopt 配置 / perform + 错误映射 |
| `common/src/deepseek.cpp` | 2 个 TODO：env 读 config / chat 主流程 |
| `common/CMakeLists.txt` | 加 `find_package(CURL REQUIRED)` + 两个新源文件 + link `CURL::libcurl` |
| `labs/lab03_http_client/CMakeLists.txt` | 注册 2 个 gtest + 1 个 demo 可执行文件 + 1 个 python e2e test |
| `labs/lab03_http_client/src/chat_demo.cpp` | 1 个 TODO：读 stdin、构 client、打印回复 |
| 顶层 `CMakeLists.txt` + `README.md` | `ALL_LABS` 加 lab03、README 索引加一行 |

已替你写好、**不用改**的部分：4 个头文件、`FakeHttpClient`、所有 gtest 测试、e2e python、本 README。

---

## C++ 提示

### 1. 自定义 deleter 给 unique_ptr

```cpp
struct CurlDeleter {
    void operator()(CURL* h) const { curl_easy_cleanup(h); }
};
using CurlHandle = std::unique_ptr<CURL, CurlDeleter>;

CurlHandle h{curl_easy_init()};   // 析构时自动调 curl_easy_cleanup
```

两种写法：
- `struct + operator()`：deleter 是**空对象**（empty class），编译器优化掉，`unique_ptr` 还是一个指针的大小。**推荐。**
- `decltype(&fn)` 函数指针：`unique_ptr<T, decltype(&curl_easy_cleanup)>`，size = 2 个指针，每次构造还要传一遍函数指针。简洁但浪费。

### 2. libcurl write callback 的 C 签名

```cpp
extern "C" size_t WriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata);
```

注意：
- 签名是固定的，C-ABI（虽然 libcurl 已经在 `.h` 里 `extern "C"` 了，但你写实现时显式标 `extern "C"` 或加 `static` 限制内部可见性，都行）。
- 返回值必须等于实际写入字节数；返回别的 libcurl 会当失败。

### 3. pImpl 模式

`http_curl.hpp` **不 include `<curl/curl.h>`**，只在头里 `struct Impl;` 前向声明，`std::unique_ptr<Impl>` 持有它。`.cpp` 里再定义 `struct Impl`。

好处：下游 link `cppagents_common` 的 target，编译它们时**不需要看到 libcurl 头**。对编译时间是真金白银的优化（curl 头很大）。

### 4. `extern "C"` 与 callback

C++ lambda 在没捕获的时候**可以**隐式转换成 C 函数指针 —— 但有些编译器对"传给 C-ABI 接口"还是会警告。最稳的写法是把 callback 写成 namespace 内的 free function 或 file-static function。

---

## 如何验证

```bash
# 全量
./scripts/run_all_tests.sh

# 只 lab03（含 e2e）
./scripts/run_all_tests.sh lab03

# 只跑 gtest 部分（e2e 跳过）
ctest --test-dir build -R "lab03_(result|deepseek)"

# 直接玩 demo
echo "Hello, who are you?" | ./build/labs/lab03_http_client/lab03_chat_demo
```

**期望：** 8 个测试 100% 通过（e2e 在缺 key 时 SKIPPED，仍计入 pass）。

---

## 延伸阅读

- [libcurl easy interface](https://curl.se/libcurl/c/libcurl-easy.html)
- [libcurl WRITEFUNCTION semantics](https://curl.se/libcurl/c/CURLOPT_WRITEFUNCTION.html)
- [cppreference: `std::unique_ptr` with custom deleters](https://en.cppreference.com/w/cpp/memory/unique_ptr)
- [cppreference: `std::variant` & `std::holds_alternative`](https://en.cppreference.com/w/cpp/utility/variant)
- [DeepSeek API: Authentication & base_url](https://api-docs.deepseek.com/zh-cn/)
- [Herb Sutter — GotW: pImpl idiom](https://herbsutter.com/gotw/_100/)

---

## 毕业到 `common/`

与 Lab 2 同理：`Result` / `HttpClient` / `CurlHttpClient` / `DeepSeekClient` 直接落在 `common/`，因为它们注定要被 Lab 4+（工具调用 / agent loop）复用。

**下一站：** Lab 4 —— 工具定义与 JSON Schema（`Tool` 类型、tool registry、参数验证）。
````

---

## 附录 B：`http_curl.cpp` 参考实现

> 卡住时对照。**不要先看**，自己撞过墙再看一眼参考的体感比直接抄好得多。

```cpp
#include "cppagents/http_curl.hpp"

#include <curl/curl.h>

#include <cstdlib>
#include <string>

namespace cppagents {

namespace {

struct CurlDeleter {
    void operator()(CURL* h) const { if (h) curl_easy_cleanup(h); }
};
using CurlHandle = std::unique_ptr<CURL, CurlDeleter>;

class CurlHeaderList {
public:
    ~CurlHeaderList() { if (list_) curl_slist_free_all(list_); }
    void append(const std::string& header) {
        list_ = curl_slist_append(list_, header.c_str());
    }
    curl_slist* raw() const { return list_; }
private:
    curl_slist* list_ = nullptr;
};

extern "C" size_t WriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* buf = static_cast<std::string*>(userdata);
    const size_t bytes = size * nmemb;
    buf->append(ptr, bytes);
    return bytes;
}

}  // namespace

struct CurlHttpClient::Impl {
    CurlHandle handle;
};

CurlHttpClient::CurlHttpClient() : impl_(std::make_unique<Impl>()) {
    impl_->handle = CurlHandle{curl_easy_init()};
    if (!impl_->handle) std::abort();    // OOM / init failure: programmer error per spec § 6
}

CurlHttpClient::~CurlHttpClient() = default;

Result<HttpResponse> CurlHttpClient::send(const HttpRequest& req) {
    CURL* h = impl_->handle.get();
    curl_easy_reset(h);

    CurlHeaderList headers;
    for (const auto& [k, v] : req.headers) {
        headers.append(k + ": " + v);
    }

    std::string body;
    curl_easy_setopt(h, CURLOPT_URL,             req.url.c_str());
    curl_easy_setopt(h, CURLOPT_CUSTOMREQUEST,   req.method.c_str());
    curl_easy_setopt(h, CURLOPT_POSTFIELDS,      req.body.c_str());
    curl_easy_setopt(h, CURLOPT_POSTFIELDSIZE,   static_cast<long>(req.body.size()));
    curl_easy_setopt(h, CURLOPT_TIMEOUT_MS,      static_cast<long>(req.timeout.count()));
    curl_easy_setopt(h, CURLOPT_WRITEFUNCTION,   &WriteCallback);
    curl_easy_setopt(h, CURLOPT_WRITEDATA,       &body);
    curl_easy_setopt(h, CURLOPT_HTTPHEADER,      headers.raw());
    curl_easy_setopt(h, CURLOPT_NOSIGNAL,        1L);

    CURLcode code = curl_easy_perform(h);
    if (code != CURLE_OK) {
        return Error{curl_easy_strerror(code), "network", std::nullopt};
    }

    long status = 0;
    curl_easy_getinfo(h, CURLINFO_RESPONSE_CODE, &status);

    return HttpResponse{.status = static_cast<int>(status), .body = std::move(body)};
}

}  // namespace cppagents
```
