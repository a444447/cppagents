#pragma once

#include <chrono>
#include <string>
#include <utility>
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
