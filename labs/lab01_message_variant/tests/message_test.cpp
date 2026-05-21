#include <gtest/gtest.h>

#include <variant>

#include "cppagents/lab01/message.hpp"

using namespace cppagents::lab01;

TEST(Lab01Message, ConstructSystem) {
    Message msg = SystemMessage{"You are helpful."};
    EXPECT_EQ(role(msg), Role::System);
}

TEST(Lab01Message, ConstructUser) {
    Message msg = UserMessage{"Hello"};
    EXPECT_EQ(role(msg), Role::User);
}

TEST(Lab01Message, ConstructAssistantTextOnly) {
    Message msg = AssistantMessage{.content = "Hi there"};
    EXPECT_EQ(role(msg), Role::Assistant);

    const auto& am = std::get<AssistantMessage>(msg);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "Hi there");
    EXPECT_TRUE(am.tool_calls.empty());
}

TEST(Lab01Message, ConstructAssistantWithToolCalls) {
    AssistantMessage am;
    am.content = std::nullopt;
    am.tool_calls.push_back(
        ToolCall{.id = "call_1", .name = "get_time", .arguments = "{}"});
    Message msg = am;

    EXPECT_EQ(role(msg), Role::Assistant);
    const auto& got = std::get<AssistantMessage>(msg);
    EXPECT_FALSE(got.content.has_value());
    ASSERT_EQ(got.tool_calls.size(), 1u);

    // structured bindings over a plain struct
    const auto& [id, name, args] = got.tool_calls.front();
    EXPECT_EQ(id, "call_1");
    EXPECT_EQ(name, "get_time");
    EXPECT_EQ(args, "{}");
}

TEST(Lab01Message, ConstructTool) {
    Message msg = ToolMessage{.content = "12:00", .tool_call_id = "call_1"};
    EXPECT_EQ(role(msg), Role::Tool);
}

TEST(Lab01Message, RoleToString) {
    EXPECT_EQ(to_string(Role::System), "system");
    EXPECT_EQ(to_string(Role::User), "user");
    EXPECT_EQ(to_string(Role::Assistant), "assistant");
    EXPECT_EQ(to_string(Role::Tool), "tool");
}

TEST(Lab01Message, EqualityIsDefaulted) {
    Message a = UserMessage{"hi"};
    Message b = UserMessage{"hi"};
    Message c = UserMessage{"bye"};
    Message d = SystemMessage{"hi"};
    EXPECT_EQ(a, b);
    EXPECT_NE(a, c);
    EXPECT_NE(a, d);  // different alternative => not equal
}
