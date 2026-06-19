#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <vector>

#include "cppagents/chat.hpp"
#include "cppagents/chat_json.hpp"
#include "cppagents/message.hpp"
#include "cppagents/tool.hpp"
#include "cppagents/tool_json.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

ToolSchema make_echo_schema() {
    ToolSchema s;
    s.name = "echo";
    s.description = "Echo";
    s.properties["message"] = {"string", "text"};
    s.required = {"message"};
    return s;
}

}  // namespace

TEST(Lab04ChatRequestTools, OmitsToolsWhenAbsent) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(UserMessage{"hi"});

    json j = req;
    EXPECT_FALSE(j.contains("tools"));
}

TEST(Lab04ChatRequestTools, SerializesToolsWhenPresent) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(UserMessage{"hi"});
    req.tools = std::vector<ToolSchema>{make_echo_schema()};

    json j = req;
    ASSERT_TRUE(j.contains("tools"));
    ASSERT_EQ(j.at("tools").size(), 1u);
    EXPECT_EQ(j.at("tools").at(0).at("function").at("name"), "echo");
}

TEST(Lab04ChatRequestTools, RoundTrip) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(UserMessage{"hi"});
    req.tools = std::vector<ToolSchema>{make_echo_schema()};

    json j = req;
    ChatRequest back = j.get<ChatRequest>();
    EXPECT_EQ(req, back);
}
