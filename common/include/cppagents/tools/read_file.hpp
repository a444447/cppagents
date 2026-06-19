#pragma once

#include <string>

#include <nlohmann/json.hpp>

#include "cppagents/result.hpp"
#include "cppagents/tool.hpp"
#include "cppagents/tool_registry.hpp"

namespace cppagents::tools {

struct ReadFileArgs {
    std::string path;
};

inline void from_json(const nlohmann::json& j, ReadFileArgs& a) {
    j.at("path").get_to(a.path);
}

// Build the schema for this tool.
ToolSchema read_file_schema();

// Core implementation. Exposed so tests can call it directly without going
// through the registry. Returns the file contents on success.
Result<std::string> read_file_impl(const std::string& path);

// One-shot helper to register this tool into a ToolRegistry.
void register_read_file(ToolRegistry& reg);

}  // namespace cppagents::tools
