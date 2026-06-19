#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/tool.hpp"

namespace cppagents {

void to_json(nlohmann::json& j, const ToolProperty& p);
void from_json(const nlohmann::json& j, ToolProperty& p);

void to_json(nlohmann::json& j, const ToolSchema& s);
void from_json(const nlohmann::json& j, ToolSchema& s);

}  // namespace cppagents
