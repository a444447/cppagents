#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <vector>

#include "cppagents/lab01/message.hpp"
#include "cppagents/lab01/message_json.hpp"

using namespace cppagents::lab01;
using nlohmann::json;

TEST(Lab01MessageJson, SystemToJson) {
    json j = Message{SystemMessage{"You are helpful."}};
    EXPECT_EQ(j.at("role"), "system");
    EXPECT_EQ(j.at("content"), "You are helpful.");
}

TEST(Lab01MessageJson, UserToJson) {
    json j = Message{UserMessage{"Hello"}};
    EXPECT_EQ(j.at("role"), "user");
    EXPECT_EQ(j.at("content"), "Hello");
}

TEST(Lab01MessageJson, AssistantTextToJson) {
    json j = Message{AssistantMessage{.content = "Hi"}};
    EXPECT_EQ(j.at("role"), "assistant");
    EXPECT_EQ(j.at("content"), "Hi");
    EXPECT_FALSE(j.contains("tool_calls"));
}

TEST(Lab01MessageJson, AssistantToolCallToJson) {
    AssistantMessage am;
    am.content = std::nullopt;
    am.tool_calls.push_back(
        ToolCall{.id = "call_1", .name = "get_time", .arguments = "{}"});
    json j = Message{am};

    EXPECT_EQ(j.at("role"), "assistant");
    EXPECT_TRUE(j.at("content").is_null());
    ASSERT_TRUE(j.contains("tool_calls"));
    ASSERT_EQ(j.at("tool_calls").size(), 1u);

    const json& tc = j.at("tool_calls").at(0);
    EXPECT_EQ(tc.at("id"), "call_1");
    EXPECT_EQ(tc.at("type"), "function");
    EXPECT_EQ(tc.at("function").at("name"), "get_time");
    EXPECT_EQ(tc.at("function").at("arguments"), "{}");
}

TEST(Lab01MessageJson, ToolToJson) {
    json j = Message{ToolMessage{.content = "12:00", .tool_call_id = "call_1"}};
    EXPECT_EQ(j.at("role"), "tool");
    EXPECT_EQ(j.at("content"), "12:00");
    EXPECT_EQ(j.at("tool_call_id"), "call_1");
}

TEST(Lab01MessageJson, FromJsonUser) {
    json j = {{"role", "user"}, {"content", "Hello"}};
    Message msg = j.get<Message>();
    EXPECT_EQ(role(msg), Role::User);
    EXPECT_EQ(std::get<UserMessage>(msg).content, "Hello");
}

TEST(Lab01MessageJson, FromJsonAssistantToolCall) {
    json j = {
        {"role", "assistant"},
        {"content", nullptr},
        {"tool_calls", json::array({
            {
                {"id", "call_9"},
                {"type", "function"},
                {"function", {{"name", "search"},
                              {"arguments", "{\"q\":\"x\"}"}}},
            },
        })},
    };
    Message msg = j.get<Message>();
    const auto& am = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(am.content.has_value());
    ASSERT_EQ(am.tool_calls.size(), 1u);
    EXPECT_EQ(am.tool_calls[0].id, "call_9");
    EXPECT_EQ(am.tool_calls[0].name, "search");
    EXPECT_EQ(am.tool_calls[0].arguments, "{\"q\":\"x\"}");
}

TEST(Lab01MessageJson, FromJsonToolMessage) {
    json j = {{"role", "tool"},
              {"content", "12:00"},
              {"tool_call_id", "call_1"}};
    Message msg = j.get<Message>();
    const auto& tm = std::get<ToolMessage>(msg);
    EXPECT_EQ(tm.content, "12:00");
    EXPECT_EQ(tm.tool_call_id, "call_1");
}

TEST(Lab01MessageJson, UnknownRoleThrows) {
    json j = {{"role", "wizard"}, {"content", "poof"}};
    EXPECT_THROW(j.get<Message>(), std::exception);
}

TEST(Lab01MessageJson, RoundTripAllRoles) {
    std::vector<Message> originals;
    originals.push_back(SystemMessage{"sys prompt"});
    originals.push_back(UserMessage{"a question"});
    originals.push_back(AssistantMessage{.content = "an answer"});
    {
        AssistantMessage am;
        am.content = std::nullopt;
        am.tool_calls.push_back(
            ToolCall{.id = "c1", .name = "f", .arguments = "{}"});
        originals.push_back(am);
    }
    originals.push_back(
        ToolMessage{.content = "result", .tool_call_id = "c1"});

    for (const auto& original : originals) {
        json j = original;
        Message back = j.get<Message>();
        EXPECT_EQ(original, back);
    }
}
