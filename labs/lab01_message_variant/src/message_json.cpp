#include "cppagents/lab01/message_json.hpp"

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>


namespace cppagents::lab01 {

void to_json(nlohmann::json& j, const ToolCall& tc) {
    // TODO(lab01): 序列化成 OpenAI 的 tool_call 形态：
    //   {"id": tc.id,
    //    "type": "function",
    //    "function": {"name": tc.name, "arguments": tc.arguments}}
    j = nlohmann::json{
        {"id", tc.id},
        {"type", "function"},
        {"function", {{"name", tc.name}, {"arguments", tc.arguments}}}
    };

}

void from_json(const nlohmann::json& j, ToolCall& tc) {
    // TODO(lab01): 从上面那个形态里反解出 tc.id / tc.name / tc.arguments。
    //   name 和 arguments 在嵌套的 "function" 对象里。
    //   用 j.at(...) 读取，键缺失时希望它抛异常。
    tc.id = j.at("id").get<std::string>();
    tc.name = j.at("function").at("name").get<std::string>();
    tc.arguments = j.at("function").at("arguments").get<std::string>();
}

void from_json(const nlohmann::json& j, SystemMessage& m) {
    // TODO(lab01): 从 {"role": "system", "content": ...} 里读 content。
    m.content = j.at("content").get<std::string>();
}

void from_json(const nlohmann::json& j, UserMessage& m) {
    m.content = j.at("content").get<std::string>();
}

void from_json(const nlohmann::json& j, AssistantMessage& m) {
    // TODO(lab01):
    //   - content 可能是 null 或缺失：用 j.value("content", std::nullopt) 读成 optional。
    //   - tool_calls 可能缺失：用 j.value("tool_calls", std::vector<ToolCall>{}) 读成 vector。
    if (!j.contains("content") || j.at("content").is_null()) {
        m.content = std::nullopt;
    } else {
        m.content = j.at("content").get<std::string>();
    }
    m.tool_calls = j.value("tool_calls", std::vector<ToolCall>{});
}

void from_json(const nlohmann::json& j, ToolMessage& m) {
    // TODO(lab01): 从 {"role": "tool", "content": ..., "tool_call_id": ...}
    //   里读 content 和 tool_call_id。
    m.content = j.at("content").get<std::string>();
    m.tool_call_id = j.at("tool_call_id").get<std::string>();
}



void to_json(nlohmann::json& j, const SystemMessage& m) {
    // TODO(lab01): {"role": "system", "content": m.content}
    j = nlohmann::json{
        {"role", "system"},
        {"content", m.content}
    };
}

void to_json(nlohmann::json& j, const UserMessage& m) {
    // TODO(lab01): {"role": "user", "content": m.content}
    j = nlohmann::json{
        {"role", "user"},
        {"content", m.content}
    };

}

void to_json(nlohmann::json& j, const AssistantMessage& m) {
    // TODO(lab01): {"role": "assistant", ...}
    //   - "content" 键必须存在：有值时写字符串，无值时写 nullptr。
    //   - "tool_calls" 键仅在 m.tool_calls 非空时才写出
    //     （vector<ToolCall> 可以直接赋给 json，会逐个调用 ToolCall 的 to_json）。
    j = nlohmann::json{{"role", "assistant"}};
    if (m.content) {
        j["content"] = *m.content;
    } else {
        j["content"] = nullptr;
    }
    if (!m.tool_calls.empty()) {
        j["tool_calls"] = m.tool_calls;
    }
}

void to_json(nlohmann::json& j, const ToolMessage& m) {
    // TODO(lab01): {"role": "tool",
    //               "content": m.content,
    //               "tool_call_id": m.tool_call_id}
    j = nlohmann::json{
        {"role", "tool"},
        {"content", m.content},
        {"tool_call_id", m.tool_call_id}
    };
}

void to_json(nlohmann::json& j, const Message& msg) {
    // TODO(lab01): 用 std::visit 把 msg 分发到上面对应 alternative 的 to_json。
    //   提示：一个泛型 lambda [&](const auto& m){ to_json(j, m); } 就够了。
    std::visit([&](const auto& m) { to_json(j, m); }, msg);
}

void from_json(const nlohmann::json& j, Message& msg) {
    // TODO(lab01):
    //   1. 读出 "role" 字段（字符串）。
    //   2. 按 role 的值构造对应的消息类型并赋给 msg：
    //        "system"    -> SystemMessage
    //        "user"      -> UserMessage
    //        "assistant" -> AssistantMessage（content 可能是 null/缺失；
    //                       tool_calls 可能缺失）
    //        "tool"      -> ToolMessage
    //   3. 其他 role 值：throw std::invalid_argument(...)。
    const auto role = j.at("role").get<std::string>();
    if (role == "system") {
        msg = j.get<SystemMessage>();
    } else if (role == "user") {
        msg = j.get<UserMessage>();
    } else if (role == "assistant") {
        msg = j.get<AssistantMessage>();
    } else if (role == "tool") {
        msg = j.get<ToolMessage>();
    } else {
        throw std::invalid_argument("unknown message role: " + role);
    }
}

}  // namespace cppagents::lab01
