#include "cppagents/tool_registry.hpp"

namespace cppagents {

Result<std::string> ToolRegistry::dispatch(const std::string& name,
                                           const nlohmann::json& args) const {
    // TODO(lab04-F):
    //   (1) 在 TODO(lab04-2) 的容器里查 name；
    //   (2) 没找到 → Error{message="unknown tool: " + name, category="tool"};
    //   (3) 找到 → 调它的 invoke(args)，原样返回。
    (void)name; (void)args;
    return Error{"not implemented", "tool", std::nullopt};
}

std::vector<ToolSchema> ToolRegistry::list_schemas() const {
    // TODO(lab04-F): 遍历容器，收集每个 Tool 的 schema()。
    //   返回 std::vector<ToolSchema>。
    return {};
}

bool ToolRegistry::has(const std::string& name) const {
    // TODO(lab04-F): 一行 .contains / .find != end()
    (void)name;
    return false;
}

std::size_t ToolRegistry::size() const {
    // TODO(lab04-F): 一行 .size()
    return 0;
}

}  // namespace cppagents
