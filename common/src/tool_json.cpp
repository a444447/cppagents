#include "cppagents/tool_json.hpp"

namespace cppagents {

void to_json(nlohmann::json& j, const ToolProperty& p) {
    // TODO(lab04-B): {"type": p.type, "description": p.description}
    j = nlohmann::json{
        {"type", p.type},
        {"description", p.description}
    };
}

void from_json(const nlohmann::json& j, ToolProperty& p) {
    // TODO(lab04-B): 反向，用 .at(...).get_to(...) 简洁些。
    j.at("type").get_to(p.type);
    j.at("description").get_to(p.description);
}

void to_json(nlohmann::json& j, const ToolSchema& s) {
    // TODO(lab04-C): 按 OpenAI tools schema 序列化：
    //
    //   {
    //     "type": "function",
    //     "function": {
    //       "name": s.name,
    //       "description": s.description,
    //       "parameters": {
    //         "type": "object",
    //         "properties": { /* 把 s.properties 转成 json object */ },
    //         "required": s.required
    //       }
    //     }
    //   }
    //
    //   提示：把 std::map<string, ToolProperty> 转成 json object：
    //     nlohmann::json props = nlohmann::json::object();
    //     for (const auto& [k, v] : s.properties) props[k] = v;   // 触发 ToolProperty 的 to_json
    nlohmann::json props = nlohmann::json::object();
    for (const auto& [k, v] : s.properties) {
        props[k] = v;
    }
    j = nlohmann::json{
        {"type", "function"},
        {"function", {
            {"name", s.name},
            {"description", s.description},
            {"parameters", {
                {"type", "object"},
                {"properties", props},
                {"required", s.required}
            }}
        }}
    };
}

void from_json(const nlohmann::json& j, ToolSchema& s) {
    // TODO(lab04-D): 反向。注意要钻进 j.at("function") 里读 name / description /
    //   parameters；properties 是 json object，遍历每个 key：
    //     const auto& props = j.at("function").at("parameters").at("properties");
    //     for (auto it = props.begin(); it != props.end(); ++it) {
    //         s.properties[it.key()] = it.value().get<ToolProperty>();
    //     }
    //   required 是字符串数组，直接 get_to。
    s.name = j.at("function").at("name").get<std::string>();
    s.description = j.at("function").at("description").get<std::string>();
    const auto& props = j.at("function").at("parameters").at("properties");
    for (auto it = props.begin(); it != props.end(); ++it) {
        s.properties[it.key()] = it.value().get<ToolProperty>();
    }
    j.at("function").at("parameters").at("required").get_to(s.required);
}

}  // namespace cppagents
