#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "cppagents/result.hpp"

namespace cppagents {

// One parameter in a tool's JSON Schema.
struct ToolProperty {
    std::string type;          // "string" / "integer" / "boolean"
    std::string description;
    bool operator==(const ToolProperty&) const = default;
};

// OpenAI-compatible tool schema. Value type, JSON-serializable.
// 这是数据类，公共字段全给 —— tests 会直接构造它。
struct ToolSchema {
    std::string name;
    std::string description;
    std::map<std::string, ToolProperty> properties;   // 有序 map 让序列化输出稳定
    std::vector<std::string> required;
    bool operator==(const ToolSchema&) const = default;
};


// A tool = a schema + an erased callback. The registry stores Tool instances;
// callers normally don't construct Tool directly (they go through
// ToolRegistry::register_tool which does the type erasure).
class Tool {
public:
    using Callback = std::function<Result<std::string>(const nlohmann::json&)>;

    Tool(ToolSchema schema, Callback callback);

    const ToolSchema& schema() const;
    Result<std::string> invoke(const nlohmann::json& args) const;

private:
    // TODO(lab04-1): 想想用什么字段存 schema 和 callback。
    //   提示：value 类型即可，不需要指针 / unique_ptr。
    //   schema 字段一旦放好，accessor schema() 就是单行 return；
    //   callback 字段同理。
    ToolSchema schema_;
    Callback callback_;
};

}  // namespace cppagents
