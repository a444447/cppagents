#include "cppagents/lab01/message.hpp"

#include <variant>

#include "cppagents/lab01/overload.hpp"

namespace cppagents::lab01 {

Role role(const Message& msg) {
    // TODO(lab01): 用 std::visit + overload{...} 对 msg 做类型分发。
    //   为四个 alternative 各写一个 lambda，分别返回对应的 Role。
    //   提示：overload 模式见 overload.hpp 和 README "C++ 新特性提示 #2"。
    return std::visit(overload{
                   [](const SystemMessage&) { return Role::System; },
                   [](const UserMessage&) { return Role::User; },
                   [](const AssistantMessage&) { return Role::Assistant; },
                   [](const ToolMessage&) { return Role::Tool; },
               },
                msg);
}

std::string_view to_string(Role r) {
    // TODO(lab01): 用 switch 把每个 Role 映射到 wire-format 字符串：
    //   System -> "system", User -> "user",
    //   Assistant -> "assistant", Tool -> "tool"。
   switch(r) {
       case Role::System: return "system";
       case Role::User: return "user";
       case Role::Assistant: return "assistant";
       case Role::Tool: return "tool";
   }
   return "";
}

}  // namespace cppagents::lab01
