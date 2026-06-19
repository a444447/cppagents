#pragma once

#include <nlohmann/json.hpp>

#include "cppagents/result.hpp"
#include "cppagents/tool.hpp"
#include "cppagents/tool_registry.hpp"

namespace cppagents::tools {

ToolSchema echo_schema();

// Echo takes raw json args (the tool exists primarily as a foil for the
// 'unknown tool / missing arg' branches in tool_registry_test.cpp).
Result<std::string> echo_impl(const nlohmann::json& args);

void register_echo(ToolRegistry& reg);

}  // namespace cppagents::tools
