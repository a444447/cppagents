#include "cppagents/tools/echo.hpp"

namespace cppagents::tools {

ToolSchema echo_schema() {
    // TODO(lab04-J): name="echo", desc="Return the input message unchanged.",
    //   properties: "message" → {type="string", description="text to echo back"},
    //   required: ["message"].
    ToolSchema schema;
    schema.name = "echo";
    schema.description = "Return the input message unchanged.";
    schema.properties["message"] = ToolProperty{
        .type = "string",
        .description = "text to echo back"
    };
    schema.required.push_back("message");
    return schema;
}

Result<std::string> echo_impl(const nlohmann::json& args) {
    // TODO(lab04-K): 一行：return args.at("message").get<std::string>();
    //   required 校验已经在 register_tool 那层做了，这里 args["message"] 一定存在。
    return args.at("message").get<std::string>();
}

void register_echo(ToolRegistry& reg) {
    // TODO(lab04-L): 用 json 版的 typed register：
    //   reg.register_tool<nlohmann::json>(
    //       echo_schema(),
    //       [](const nlohmann::json& a) { return echo_impl(a); });
    //   注意 typed Args 写成 nlohmann::json —— if constexpr 分支会跳过转换。
    reg.register_tool<nlohmann::json>(
        echo_schema(),
        [](const nlohmann::json& a) { return echo_impl(a); });
}

}  // namespace cppagents::tools
