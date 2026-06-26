#pragma once

#include <cstddef>
#include <exception>
#include <functional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <map>
#include <nlohmann/json.hpp>

#include "cppagents/result.hpp"
#include "cppagents/tool.hpp"

namespace cppagents {

// Tool dispatch table. typed-API on the outside, erased callbacks inside.
class ToolRegistry {
public:
    // typed register: provide Args type, the registry erases it to json callback.
    //
    // If Args == nlohmann::json, the typed fn is called directly with the args.
    // Otherwise, args.get<Args>() is invoked first (requires Args to have an
    // ADL from_json overload).
    //
    // Either way: required-field validation against schema.required runs first.
    template <typename Args>
    void register_tool(ToolSchema schema,
                       std::function<Result<std::string>(const Args&)> fn);

    // Look up by name and invoke. Returns Error{category="tool"} on:
    //   - unknown name
    //   - missing required arg
    //   - typed-arg parse failure
    //   - whatever the tool itself returns
    Result<std::string> dispatch(const std::string& name,
                                 const nlohmann::json& args) const;

    // For embedding into ChatRequest.tools.
    std::vector<ToolSchema> list_schemas() const;

    bool has(const std::string& name) const;
    std::size_t size() const;

private:
    // TODO(lab04-2): 想想用什么容器存 tools。
    //   提示：tool 数量是个位数，性能不是问题。简单 map / unordered_map 都行。
    //   推荐 std::map<std::string, Tool> —— 有序，list_schemas() 输出稳定。
    //   选好后给个名字（下面模板体里要用到）。
    std::map<std::string, Tool> tools_;
};

// ---- template body lives in the header ----

template <typename Args>
void ToolRegistry::register_tool(ToolSchema schema,
                                 std::function<Result<std::string>(const Args&)> fn) {
    auto callback = [s = schema, f = std::move(fn)](const nlohmann::json& args) -> Result<std::string> {
        for (const auto& key : s.required) {
            if (!args.contains(key)) {
                return Error{
                    .message = "missing required arg: " + key,
                    .category = "tool",
                };
            }
        }
        if constexpr (std::is_same_v<Args, nlohmann::json>) {
            return f(args);
        } else {
            try {
                Args typed = args.get<Args>();   // requires ADL from_json
                return f(typed);
            } catch (const std::exception& e) {
                return Error{
                    .message = "arg parse failed: " + std::string{e.what()},
                    .category = "tool",
                };
            }
        }
    };
    auto name = schema.name;
    tools_.insert_or_assign(std::move(name), Tool{std::move(schema), std::move(callback)});
        // TODO(lab04-A): 这是 lab04 主战场。包三层：
        //
        //   (1) 把 schema 和 typed fn capture 进一个 Tool::Callback lambda，
        //       lambda 接 const nlohmann::json& args，返回 Result<std::string>。
        //
        //   (2) Lambda 体内先做 required 校验：
        //         for (const auto& key : s.required) {
        //             if (!args.contains(key)) {
        //                 return Error{
        //                     .message = "missing required arg: " + key,
        //                     .category = "tool",
        //                 };
        //             }
        //         }
        //
        //   (3) 然后用 if constexpr 分支：
        //         if constexpr (std::is_same_v<Args, nlohmann::json>) {
        //             return f(args);
        //         } else {
        //             try {
        //                 Args typed = args.get<Args>();   // requires ADL from_json
        //                 return f(typed);
        //             } catch (const std::exception& e) {
        //                 return Error{
        //                     .message = "arg parse failed: " + std::string{e.what()},
        //                     .category = "tool",
        //                 };
        //             }
        //         }
    // TODO(lab04-A): 这是 lab04 主战场。包三层：
    //
    //   (1) 把 schema 和 typed fn capture 进一个 Tool::Callback lambda，
    //       lambda 接 const nlohmann::json& args，返回 Result<std::string>。
    //
    //   (2) Lambda 体内先做 required 校验：
    //         for (const auto& key : s.required) {
    //             if (!args.contains(key)) {
    //                 return Error{
    //                     .message = "missing required arg: " + key,
    //                     .category = "tool",
    //                 };
    //             }
    //         }
    //
    //   (3) 然后用 if constexpr 分支：
    //         if constexpr (std::is_same_v<Args, nlohmann::json>) {
    //             return f(args);
    //         } else {
    //             try {
    //                 Args typed = args.get<Args>();   // requires ADL from_json
    //                 return f(typed);
    //             } catch (const std::exception& e) {
    //                 return Error{
    //                     .message = "arg parse failed: " + std::string{e.what()},
    //                     .category = "tool",
    //                 };
    //             }
    //         }
    //
    //   (4) 把 schema + lambda 包成 Tool 存进 TODO-2 的容器，
    //       key 是 schema.name。
    //
    //   小坑：capture 时 schema 复制一份（后面 (4) 还要 std::move(schema)），
    //   fn 用 std::move 进 lambda 即可。
}

}  // namespace cppagents
