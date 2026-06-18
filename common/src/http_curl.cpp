#include "cppagents/http_curl.hpp"

#include <curl/curl.h>

#include <cstdlib>
#include <string>
#include <utility>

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
struct CurlDeleter {
    void operator()(CURL* h) const {
        if (h) curl_easy_cleanup(h);
    }
};
using CurlHandle = std::unique_ptr<CURL, CurlDeleter>;


// TODO(lab03-B): 给 curl_slist* 写一个 RAII 包装。
//   它管理一个由 curl_slist_append 累积出来的 header 链表，析构时 curl_slist_free_all。
//   接口建议：
//     class CurlHeaderList {
//      public:
//       ~CurlHeaderList();   // free_all
//       void append(const std::string& header);  // "Key: Value" 形式
//       curl_slist* raw() const { return list_; }
//      private:
//       curl_slist* list_ = nullptr;
//     };
//   注意 append 内部调用 curl_slist_append(list_, s.c_str()) 后要把返回值赋回 list_。
class CurlHeaderList {
public:
    ~CurlHeaderList() {
        if (list_) curl_slist_free_all(list_);
    }

    void append(const std::string& header) {
        list_ = curl_slist_append(list_, header.c_str());
    }

    curl_slist* raw() const { return list_; }

private:
    curl_slist* list_ = nullptr;

};



// TODO(lab03-C): 写 libcurl 的 write callback。
//   签名固定：size_t WriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata);
//   - 总字节数 = size * nmemb。
//   - userdata 是我们 setopt(CURLOPT_WRITEDATA, &string_buffer) 传进来的指针，cast 回 std::string*。
//   - 把 ptr 指向的 size*nmemb 字节 append 到那个 string。
//   - 返回值必须等于实际写入字节数，否则 libcurl 视为失败。
//   提示：建议写成 extern "C" 或 namespace 内 free function。
size_t WriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata) {
    size_t total_size = size * nmemb;
    std::string* buffer = static_cast<std::string*>(userdata);
    buffer->append(ptr, total_size);
    return total_size;
}

}  // namespace

struct CurlHttpClient::Impl {
    // TODO(lab03-D): 放一个 CurlHandle 字段（用上面 TODO-A 的 type alias）。
    //   构造函数里 curl_easy_init() 一次，复用。
    CurlHandle handle;
    Impl() : handle(curl_easy_init()) {
        if (!handle) {
            std::abort();
        }
    }
};

CurlHttpClient::CurlHttpClient() : impl_(std::make_unique<Impl>()) {
    // TODO(lab03-D): 初始化 impl_->handle = CurlHandle{curl_easy_init()}；
    //   如果 init 返回 nullptr，目前先 std::abort()（这是程序员错误 / OOM，spec § 6 允许）。
}

CurlHttpClient::~CurlHttpClient() = default;

Result<HttpResponse> CurlHttpClient::send(const HttpRequest& req) {
    // TODO(lab03-E): 设置 easy options（用 curl_easy_setopt）：
    //   提示：先 curl_easy_reset(handle) 把上一次的 options 清掉，避免污染。
    //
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
    //
    //   最后：return HttpResponse{.status = static_cast<int>(status), .body = std::move(body)};

    CURL* handle = impl_->handle.get();
    curl_easy_reset(handle);

    std::string body;
    CurlHeaderList headers;
    for (const auto& [key, value] : req.headers) {
        headers.append(key + ": " + value);
    }

    curl_easy_setopt(handle, CURLOPT_URL, req.url.c_str());
    curl_easy_setopt(handle, CURLOPT_CUSTOMREQUEST, req.method.c_str());
    curl_easy_setopt(handle, CURLOPT_POSTFIELDS, req.body.c_str());
    curl_easy_setopt(handle, CURLOPT_POSTFIELDSIZE, static_cast<long>(req.body.size()));
    curl_easy_setopt(handle, CURLOPT_TIMEOUT_MS, static_cast<long>(req.timeout.count()));
    curl_easy_setopt(handle, CURLOPT_WRITEFUNCTION, &WriteCallback);
    curl_easy_setopt(handle, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(handle, CURLOPT_HTTPHEADER, headers.raw());
    curl_easy_setopt(handle, CURLOPT_NOSIGNAL, 1L);

    CURLcode code = curl_easy_perform(handle);
    if (code != CURLE_OK) {
        return Error{
            .message = curl_easy_strerror(code),
            .category = "network",
        };
    }

    long status = 0;
    curl_easy_getinfo(handle, CURLINFO_RESPONSE_CODE, &status);

    return HttpResponse{
        .status = static_cast<int>(status),
        .body = std::move(body),
    };
}

}  // namespace cppagents
