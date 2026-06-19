#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <string>

#include "cppagents/result.hpp"
#include "cppagents/tool.hpp"
#include "cppagents/tool_registry.hpp"
#include "cppagents/tools/echo.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

ToolRegistry make_registry_with_echo() {
    ToolRegistry r;
    tools::register_echo(r);
    return r;
}

}  // namespace

TEST(Lab04ToolRegistry, RegisterAndDispatch) {
    auto reg = make_registry_with_echo();
    EXPECT_TRUE(reg.has("echo"));
    EXPECT_EQ(reg.size(), 1u);

    auto r = reg.dispatch("echo", json{{"message", "hello"}});
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;
    EXPECT_EQ(get_value(r), "hello");
}

TEST(Lab04ToolRegistry, UnknownToolReturnsError) {
    auto reg = make_registry_with_echo();
    auto r = reg.dispatch("nonexistent", json::object());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "tool");
    EXPECT_NE(get_error(r).message.find("unknown tool"), std::string::npos);
}

TEST(Lab04ToolRegistry, MissingRequiredArgReturnsError) {
    auto reg = make_registry_with_echo();
    auto r = reg.dispatch("echo", json::object());  // 缺 "message"
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "tool");
    EXPECT_NE(get_error(r).message.find("missing required arg"), std::string::npos);
}

TEST(Lab04ToolRegistry, ListSchemasReturnsAllRegistered) {
    auto reg = make_registry_with_echo();
    auto schemas = reg.list_schemas();
    ASSERT_EQ(schemas.size(), 1u);
    EXPECT_EQ(schemas[0].name, "echo");
}

TEST(Lab04ToolRegistry, JsonChannelDispatch) {
    // Inline test-only tool exercised through the nlohmann::json typed channel.
    // 这一支验证：register_tool<json> 的 if constexpr 分支（直接调）。
    // typed Args + ADL from_json 的分支由 read_file_tool_test.cpp 覆盖。
    ToolRegistry reg;

    ToolSchema s;
    s.name = "add";
    s.description = "Add two integers";
    s.properties["a"] = {"integer", "first"};
    s.properties["b"] = {"integer", "second"};
    s.required = {"a", "b"};

    reg.register_tool<nlohmann::json>(s,
        [](const nlohmann::json& j) -> Result<std::string> {
            int a = j.at("a").get<int>();
            int b = j.at("b").get<int>();
            return std::to_string(a + b);
        });

    auto r = reg.dispatch("add", json{{"a", 2}, {"b", 3}});
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;
    EXPECT_EQ(get_value(r), "5");
}
