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
    //       if (!is_ok(cfg_r)) {
    //           std::cerr << get_error(cfg_r).message << "\n";
    //           return 2;
    //       }
    //
    auto cfg_r = deepseek_config_from_env();
    if (!is_ok(cfg_r)) {
        std::cerr << get_error(cfg_r).message << "\n";
        return 2; 
    }
    const DeepSeekConfig& cfg = get_value(cfg_r);
    //   (2) 从 std::cin 读全部输入到一个 std::string user_input。
    //       简单办法：
    //         std::string line, buf;
    //         while (std::getline(std::cin, line)) buf += line + "\n";
    //
    std::string line, user_input;
    while (std::getline(std::cin, line)) {
        user_input += line + "\n";
    }
    //   (3) 构 ChatRequest：单条 UserMessage{user_input}；temperature 不填。
    //         ChatRequest req;
    //         req.messages.push_back(UserMessage{buf});
    //
    ChatRequest req;
    req.model = cfg.default_model;
    req.messages.push_back(UserMessage{user_input});
    //   (4) CurlHttpClient http;
    //       DeepSeekClient client{get_value(cfg_r), http};
    //       auto resp_r = client.chat(req);
    //       if (!is_ok(resp_r)) {
    //           std::cerr << get_error(resp_r).message << "\n";
    //           return 1;
    //       }
    //
    CurlHttpClient http;
    DeepSeekClient client{cfg, http};
    std::cerr << "requested model: " << req.model << "\n";
    auto resp_r = client.chat(req);
    if (!is_ok(resp_r)) {
        std::cerr << get_error(resp_r).message << "\n";
        return 1;
    }
    //   (5) 取 choices[0].message，断言是 AssistantMessage，打印它的 content（如果有）。
    //       const auto& am = std::get<AssistantMessage>(
    //           get_value(resp_r).choices.at(0).message);
    //       if (am.content) std::cout << *am.content << "\n";
    const ChatResponse& resp = get_value(resp_r);
    std::cerr << "response model: " << resp.model << "\n";

    const auto& am = std::get<AssistantMessage>(resp.choices.at(0).message);
    if (am.content) {
        std::cout << *am.content << "\n";
    }
    return 0;
}
