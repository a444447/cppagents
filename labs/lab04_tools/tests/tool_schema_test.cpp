#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include "cppagents/tool.hpp"
#include "cppagents/tool_json.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

ToolSchema make_sample_schema() {
    ToolSchema s;
    s.name = "read_file";
    s.description = "Read a file.";
    s.properties["path"] = ToolProperty{.type = "string", .description = "the path"};
    s.required = {"path"};
    return s;
}

}  // namespace

TEST(Lab04ToolSchema, SerializeToOpenAIShape) {
    json j = make_sample_schema();
    EXPECT_EQ(j.at("type"), "function");
    EXPECT_EQ(j.at("function").at("name"), "read_file");
    EXPECT_EQ(j.at("function").at("description"), "Read a file.");
    EXPECT_EQ(j.at("function").at("parameters").at("type"), "object");
    EXPECT_EQ(j.at("function").at("parameters").at("properties").at("path").at("type"), "string");
    EXPECT_EQ(j.at("function").at("parameters").at("required").at(0), "path");
}

TEST(Lab04ToolSchema, RoundTrip) {
    ToolSchema s = make_sample_schema();
    json j = s;
    ToolSchema back = j.get<ToolSchema>();
    EXPECT_EQ(s, back);
}
