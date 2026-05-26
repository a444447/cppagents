#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <variant>

#include "cppagents/chat.hpp"
#include "cppagents/chat_json.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

// Real-world shaped DeepSeek response, assistant returned plain text.
constexpr const char* kTextResponse = R"json({
    "id": "chatcmpl-abc",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [
        {
            "index": 0,
            "message": {"role": "assistant", "content": "Hello!"},
            "finish_reason": "stop"
        }
    ],
    "usage": {"prompt_tokens": 10, "completion_tokens": 5, "total_tokens": 15}
})json";

// Real-world shaped DeepSeek response, assistant emitted a tool_call.
constexpr const char* kToolCallResponse = R"json({
    "id": "chatcmpl-xyz",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [
        {
            "index": 0,
            "message": {
                "role": "assistant",
                "content": null,
                "tool_calls": [
                    {
                        "id": "call_1",
                        "type": "function",
                        "function": {
                            "name": "get_current_time",
                            "arguments": "{}"
                        }
                    }
                ]
            },
            "finish_reason": "tool_calls"
        }
    ],
    "usage": {"prompt_tokens": 30, "completion_tokens": 8, "total_tokens": 38}
})json";

}  // namespace

TEST(Lab02ChatResponse, ParseTextResponse) {
    json j = json::parse(kTextResponse);
    ChatResponse r = j.get<ChatResponse>();

    EXPECT_EQ(r.id, "chatcmpl-abc");
    EXPECT_EQ(r.model, "deepseek-chat");
    ASSERT_EQ(r.choices.size(), 1u);
    EXPECT_EQ(r.choices[0].index, 0);
    EXPECT_EQ(r.choices[0].finish_reason, "stop");

    const auto& msg = r.choices[0].message;
    EXPECT_EQ(role(msg), Role::Assistant);
    const auto& am = std::get<AssistantMessage>(msg);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "Hello!");
    EXPECT_TRUE(am.tool_calls.empty());

    EXPECT_EQ(r.usage.prompt_tokens, 10);
    EXPECT_EQ(r.usage.completion_tokens, 5);
    EXPECT_EQ(r.usage.total_tokens, 15);
}

TEST(Lab02ChatResponse, ParseToolCallResponse) {
    json j = json::parse(kToolCallResponse);
    ChatResponse r = j.get<ChatResponse>();

    EXPECT_EQ(r.choices[0].finish_reason, "tool_calls");

    const auto& msg = r.choices[0].message;
    const auto& am = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(am.content.has_value());
    ASSERT_EQ(am.tool_calls.size(), 1u);
    EXPECT_EQ(am.tool_calls[0].id, "call_1");
    EXPECT_EQ(am.tool_calls[0].name, "get_current_time");
    EXPECT_EQ(am.tool_calls[0].arguments, "{}");
}

TEST(Lab02ChatResponse, IgnoresUnknownFields) {
    // The fixture contains "object" and "created" which our types don't
    // model. from_json must silently ignore them, not throw.
    json j = json::parse(kTextResponse);
    EXPECT_NO_THROW(j.get<ChatResponse>());
}
