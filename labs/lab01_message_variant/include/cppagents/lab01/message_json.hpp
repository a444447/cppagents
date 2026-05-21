#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/lab01/message.hpp"

namespace cppagents::lab01 {

// nlohmann/json hooks. They MUST live in the same namespace as the types
// they serialize so that nlohmann finds them via ADL (argument-dependent
// lookup). Implement all of them in src/message_json.cpp.

// ToolCall <-> {"id":..., "type":"function",
//               "function":{"name":..., "arguments":...}}
void to_json(nlohmann::json& j, const ToolCall& tc);
void from_json(const nlohmann::json& j, ToolCall& tc);

// Each message struct serializes to an object that includes its "role".
void to_json(nlohmann::json& j, const SystemMessage& m);
void to_json(nlohmann::json& j, const UserMessage& m);
void to_json(nlohmann::json& j, const AssistantMessage& m);
void to_json(nlohmann::json& j, const ToolMessage& m);

// Message-level hooks: to_json dispatches to the active alternative;
// from_json reads the "role" field and constructs the matching alternative.
void to_json(nlohmann::json& j, const Message& msg);
void from_json(const nlohmann::json& j, Message& msg);

}  // namespace cppagents::lab01
