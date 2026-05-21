#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cppagents::lab01 {

struct SystemMessage {
    std::string content;
    bool operator==(const SystemMessage&) const = default;
};

struct UserMessage {
    std::string content;
    bool operator==(const UserMessage&) const = default;
};

// One entry of an assistant message's tool_calls array.
// `arguments` holds a JSON-encoded object as a raw string (OpenAI protocol);
// parsing it is deferred to Lab 4.
struct ToolCall {
    std::string id;
    std::string name;
    std::string arguments;
    bool operator==(const ToolCall&) const = default;
};

// An assistant turn may carry text, tool calls, or both.
// `content` is nullopt when the assistant only wants to call tools.
struct AssistantMessage {
    std::optional<std::string> content;
    std::vector<ToolCall> tool_calls;
    bool operator==(const AssistantMessage&) const = default;
};

// The result fed back after a tool runs; tool_call_id links it to the
// originating ToolCall.
struct ToolMessage {
    std::string content;
    std::string tool_call_id;
    bool operator==(const ToolMessage&) const = default;
};

// SystemMessage is first so a default-constructed Message is a (harmless)
// empty system message.
using Message = std::variant<SystemMessage, UserMessage,
                             AssistantMessage, ToolMessage>;

enum class Role { System, User, Assistant, Tool };

// Returns which role the given message carries.
// Implement in src/message.cpp using std::visit + the overload pattern.
Role role(const Message& msg);

// Returns the wire-format string for a role:
// System -> "system", User -> "user", Assistant -> "assistant", Tool -> "tool".
// Implement in src/message.cpp.
std::string_view to_string(Role r);

}  // namespace cppagents::lab01
