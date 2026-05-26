#include "cppagents/message.hpp"

#include <variant>

#include "cppagents/overload.hpp"

namespace cppagents {

Role role(const Message& msg) {
    return std::visit(overload{
                          [](const SystemMessage&) { return Role::System; },
                          [](const UserMessage&) { return Role::User; },
                          [](const AssistantMessage&) { return Role::Assistant; },
                          [](const ToolMessage&) { return Role::Tool; },
                      },
                      msg);
}

std::string_view to_string(Role r) {
    switch (r) {
        case Role::System:    return "system";
        case Role::User:      return "user";
        case Role::Assistant: return "assistant";
        case Role::Tool:      return "tool";
    }
    return "";
}

}  // namespace cppagents
