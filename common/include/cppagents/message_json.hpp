#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/message.hpp"

namespace cppagents {

// nlohmann/json hooks. They MUST live in the same namespace as the types
// they serialize so that nlohmann finds them via ADL.

void to_json(nlohmann::json& j, const ToolCall& tc);
void from_json(const nlohmann::json& j, ToolCall& tc);

void to_json(nlohmann::json& j, const SystemMessage& m);
void to_json(nlohmann::json& j, const UserMessage& m);
void to_json(nlohmann::json& j, const AssistantMessage& m);
void to_json(nlohmann::json& j, const ToolMessage& m);

void to_json(nlohmann::json& j, const Message& msg);
void from_json(const nlohmann::json& j, Message& msg);

}  // namespace cppagents
