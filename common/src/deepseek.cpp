#include "cppagents/deepseek.hpp"

#include <cstdlib>     // std::getenv
#include <exception>
#include <utility>

#include <nlohmann/json.hpp>

#include "cppagents/chat_json.hpp"

namespace cppagents {

Result<DeepSeekConfig> deepseek_config_from_env() {
    // TODO(lab03-G): 从环境变量构建 DeepSeekConfig。
    //   - 必有：DEEPSEEK_API_KEY，缺失或空串 → Error{category="config"}.
    //   - 可选：DEEPSEEK_BASE_URL（默认 https://api.deepseek.com）
    //   - 可选：DEEPSEEK_MODEL（默认 "deepseek-chat"）
    //
    //   提示：const char* p = std::getenv("KEY"); if (p && *p) { ... }
    //   把读到的字段填进一个 DeepSeekConfig，再 return 它（不需要 std::move，
    //   variant 构造会做 NRVO / move）。
    const char* api_key = std::getenv("DEEPSEEK_API_KEY");
    if (api_key && *api_key) {
        DeepSeekConfig cfg;
        cfg.api_key = api_key;

        const char* base_url = std::getenv("DEEPSEEK_BASE_URL");
        if (base_url && *base_url) {
            cfg.base_url = base_url;
        }

        const char* model = std::getenv("DEEPSEEK_MODEL");
        if (model && *model) {
            cfg.default_model = model;
        }
        return cfg;
    }
    return Error{"missing DEEPSEEK_API_KEY", "config", std::nullopt};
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
    ChatRequest body = req;
    if (body.model.empty()) {
        body.model = cfg_.default_model;
    }
    nlohmann::json j = body;
    std::string payload = j.dump();
    //   (2) 组装 HttpRequest：
    //       HttpRequest hreq;
    //       hreq.url    = cfg_.base_url + "/chat/completions";
    //       hreq.method = "POST";
    //       hreq.body   = payload;
    //       hreq.headers.push_back({"Content-Type", "application/json"});
    //       hreq.headers.push_back({"Authorization", "Bearer " + cfg_.api_key});
    //
    HttpRequest hreq;
    hreq.url = cfg_.base_url + "/chat/completions";
    hreq.method = "POST";
    hreq.body = payload;
    hreq.headers.push_back({"Content-Type", "application/json"});
    hreq.headers.push_back({"Authorization", "Bearer " + cfg_.api_key});
    //   (3) 发请求 + 处理传输层错误
    //       auto raw = http_.send(hreq);
    //       if (!is_ok(raw)) return get_error(raw);  // 已是 Error，原样向上抛
    //       const HttpResponse& resp = get_value(raw);
    //
    auto raw = http_.send(hreq);
    if (!is_ok(raw)) {
        return std::get<Error>(raw);
    }
    const HttpResponse& resp = std::get<HttpResponse>(raw);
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
    if (resp.status < 200 || resp.status >= 300) {
        return Error{
            .message = "deepseek http " + std::to_string(resp.status) + ": " + resp.body,
            .category = "http",
            .http_status = resp.status,
        };
    }
    try {
        nlohmann::json rj = nlohmann::json::parse(resp.body);
        return rj.get<ChatResponse>();
    } catch (const std::exception& e) {
        return Error{
            .message = std::string("parse failed: ") + e.what(),
            .category = "parse",
        };
    }
}

}  // namespace cppagents
