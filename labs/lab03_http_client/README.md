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
