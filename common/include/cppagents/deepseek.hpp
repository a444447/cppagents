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
