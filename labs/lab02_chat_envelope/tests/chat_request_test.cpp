#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "cppagents/chat.hpp"
#include "cppagents/chat_json.hpp"

using namespace cppagents;
using nlohmann::json;

TEST(Lab02ChatRequest, MinimalRequestToJson) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(UserMessage{"hi"});

    json j = req;
    EXPECT_EQ(j.at("model"), "deepseek-chat");
    ASSERT_EQ(j.at("messages").size(), 1u);
    EXPECT_EQ(j.at("messages").at(0).at("role"), "user");
    EXPECT_EQ(j.at("messages").at(0).at("content"), "hi");
    EXPECT_FALSE(j.contains("temperature"));
    EXPECT_FALSE(j.contains("max_tokens"));
}

TEST(Lab02ChatRequest, WithOptionalFields) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(SystemMessage{"sys"});
    req.messages.push_back(UserMessage{"hi"});
    req.temperature = 0.7;
    req.max_tokens = 1024;

    json j = req;
    EXPECT_DOUBLE_EQ(j.at("temperature").get<double>(), 0.7);
    EXPECT_EQ(j.at("max_tokens").get<int>(), 1024);
    EXPECT_EQ(j.at("messages").size(), 2u);
}

TEST(Lab02ChatRequest, RoundTrip) {
    ChatRequest req;
    req.model = "deepseek-chat";
    req.messages.push_back(SystemMessage{"sys"});
    req.messages.push_back(UserMessage{"hi"});
    req.temperature = 0.5;

    json j = req;
    ChatRequest back = j.get<ChatRequest>();
    EXPECT_EQ(req, back);
}
