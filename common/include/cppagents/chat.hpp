#pragma once

#include <optional>
#include <string>
#include <vector>
#include "cppagents/tool.hpp"
#include "cppagents/message.hpp"

namespace cppagents {

// One outbound chat completion call to the LLM.
// `tools` is intentionally NOT modelled here — it requires a Tool type
// that arrives in Lab 4. Lab 2 only covers the message envelope.
struct ChatRequest {
    std::string model;                       // e.g. "deepseek-chat"
    std::vector<Message> messages;
    std::optional<double> temperature;       // typically 0..2
    std::optional<int> max_tokens;
    std::optional<std::vector<ToolSchema>> tools;  // Lab 4
    bool operator==(const ChatRequest&) const = default;
};

// Token accounting returned by the API.
struct Usage {
    int prompt_tokens = 0;
    int completion_tokens = 0;
    int total_tokens = 0;
    bool operator==(const Usage&) const = default;
};

// One alternative the model produced. We almost always look at choices[0].
struct Choice {
    int index = 0;
    Message message;
    // "stop" / "tool_calls" / "length" / "content_filter" / ... — kept as
    // a plain string because the value space is open and downstream code
    // only needs equality comparisons.
    std::string finish_reason;
    bool operator==(const Choice&) const = default;
};

// One inbound chat completion response from the LLM.
// We deliberately do NOT model the "object" and "created" fields the
// server sends; they are noise for our purposes and from_json simply
// ignores them.
struct ChatResponse {
    std::string id;
    std::string model;
    std::vector<Choice> choices;
    Usage usage;
    bool operator==(const ChatResponse&) const = default;
};

}  // namespace cppagents
