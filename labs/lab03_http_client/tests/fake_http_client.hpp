#pragma once

#include <deque>
#include <utility>
#include <vector>

#include "cppagents/http.hpp"
#include "cppagents/result.hpp"

namespace cppagents::testing {

// Test double for HttpClient: records every request, returns pre-queued
// responses in FIFO order. Returns a config-category Error if asked for a
// response when the queue is empty (so tests fail loudly rather than hang).
class FakeHttpClient : public HttpClient {
public:
    void enqueue(HttpResponse resp) { responses_.emplace_back(std::move(resp)); }
    void enqueue_error(Error err)   { responses_.emplace_back(std::move(err)); }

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
