#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <string>
#include <variant>

#include "cppagents/chat.hpp"
#include "cppagents/deepseek.hpp"
#include "cppagents/message.hpp"
#include "cppagents/result.hpp"

#include "fake_http_client.hpp"

using namespace cppagents;
using cppagents::testing::FakeHttpClient;
using nlohmann::json;

namespace {

constexpr const char* kTextResponse = R"json({
    "id": "chatcmpl-abc",
    "object": "chat.completion",
    "created": 1717000000,
    "model": "deepseek-chat",
    "choices": [{"index": 0, "message": {"role": "assistant", "content": "hi"}, "finish_reason": "stop"}],
    "usage": {"prompt_tokens": 1, "completion_tokens": 1, "total_tokens": 2}
})json";

DeepSeekConfig make_cfg() {
    return DeepSeekConfig{
        .api_key = "test-key",
        .base_url = "https://api.deepseek.test",
        .default_model = "deepseek-chat",
    };
}

ChatRequest make_minimal_req() {
    ChatRequest r;
    r.messages.push_back(UserMessage{"hi"});
    return r;
}

}  // namespace

TEST(Lab03DeepSeek, SendsAuthorizedJsonPost) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;

    ASSERT_EQ(fake.requests().size(), 1u);
    const auto& sent = fake.requests().front();
    EXPECT_EQ(sent.url, "https://api.deepseek.test/chat/completions");
    EXPECT_EQ(sent.method, "POST");

    bool saw_auth = false, saw_ct = false;
    for (const auto& [k, v] : sent.headers) {
        if (k == "Authorization" && v == "Bearer test-key") saw_auth = true;
        if (k == "Content-Type" && v == "application/json")  saw_ct  = true;
    }
    EXPECT_TRUE(saw_auth);
    EXPECT_TRUE(saw_ct);

    json body = json::parse(sent.body);
    EXPECT_EQ(body.at("model"), "deepseek-chat");
    EXPECT_EQ(body.at("messages").size(), 1u);
}

TEST(Lab03DeepSeek, DefaultsModelFromConfig) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekConfig cfg = make_cfg();
    cfg.default_model = "deepseek-reasoner";
    DeepSeekClient client{cfg, fake};

    ChatRequest req = make_minimal_req();
    req.model = "";  // explicitly blank
    auto r = client.chat(req);
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;

    json body = json::parse(fake.requests().front().body);
    EXPECT_EQ(body.at("model"), "deepseek-reasoner");
}

TEST(Lab03DeepSeek, ParsesAssistantContent) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = kTextResponse});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;

    const ChatResponse& resp = get_value(r);
    ASSERT_EQ(resp.choices.size(), 1u);
    const auto& am = std::get<AssistantMessage>(resp.choices[0].message);
    ASSERT_TRUE(am.content.has_value());
    EXPECT_EQ(*am.content, "hi");
}

TEST(Lab03DeepSeek, MapsHttpErrorToErrorResult) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 401, .body = R"({"error":"bad key"})"});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "http");
    ASSERT_TRUE(get_error(r).http_status.has_value());
    EXPECT_EQ(*get_error(r).http_status, 401);
}

TEST(Lab03DeepSeek, PropagatesTransportError) {
    FakeHttpClient fake;
    fake.enqueue_error(Error{"dns failed", "network", std::nullopt});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "network");
}

TEST(Lab03DeepSeek, MapsParseErrorWhenBodyMalformed) {
    FakeHttpClient fake;
    fake.enqueue(HttpResponse{.status = 200, .body = "not json"});

    DeepSeekClient client{make_cfg(), fake};
    auto r = client.chat(make_minimal_req());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "parse");
}
