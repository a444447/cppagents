#pragma once

#include <memory>

#include "cppagents/http.hpp"

namespace cppagents {

// libcurl-backed HTTP client. Each instance owns one CURL easy handle
// (initialised in the constructor) and reuses it for subsequent calls.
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
