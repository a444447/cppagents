#include "cppagents/message_json.hpp"

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace cppagents {

void to_json(nlohmann::json& j, const ToolCall& tc) {
    j = nlohmann::json{
        {"id", tc.id},
        {"type", "function"},
        {"function", {{"name", tc.name}, {"arguments", tc.arguments}}},
    };
}

void from_json(const nlohmann::json& j, ToolCall& tc) {
    tc.id = j.at("id").get<std::string>();
    tc.name = j.at("function").at("name").get<std::string>();
    tc.arguments = j.at("function").at("arguments").get<std::string>();
}

// Per-alternative from_json overloads — used by from_json(json, Message&)
// below via ADL (j.get<SystemMessage>() etc.). They are TU-local; the public
// API for parsing a Message goes through from_json(json, Message&).

void from_json(const nlohmann::json& j, SystemMessage& m) {
    m.content = j.at("content").get<std::string>();
}

void from_json(const nlohmann::json& j, UserMessage& m) {
    m.content = j.at("content").get<std::string>();
}

void from_json(const nlohmann::json& j, AssistantMessage& m) {
    if (!j.contains("content") || j.at("content").is_null()) {
        m.content = std::nullopt;
    } else {
        m.content = j.at("content").get<std::string>();
    }
    m.tool_calls = j.value("tool_calls", std::vector<ToolCall>{});
}

void from_json(const nlohmann::json& j, ToolMessage& m) {
    m.content = j.at("content").get<std::string>();
    m.tool_call_id = j.at("tool_call_id").get<std::string>();
}

void to_json(nlohmann::json& j, const SystemMessage& m) {
    j = nlohmann::json{{"role", "system"}, {"content", m.content}};
}

void to_json(nlohmann::json& j, const UserMessage& m) {
    j = nlohmann::json{{"role", "user"}, {"content", m.content}};
}

void to_json(nlohmann::json& j, const AssistantMessage& m) {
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
    j = nlohmann::json{
        {"role", "tool"},
        {"content", m.content},
        {"tool_call_id", m.tool_call_id},
    };
}

void to_json(nlohmann::json& j, const Message& msg) {
    std::visit([&](const auto& m) { to_json(j, m); }, msg);
}

void from_json(const nlohmann::json& j, Message& msg) {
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

}  // namespace cppagents
