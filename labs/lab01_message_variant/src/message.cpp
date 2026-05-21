#include "cppagents/lab01/message.hpp"

#include <variant>

#include "cppagents/lab01/overload.hpp"

namespace cppagents::lab01 {

Role role(const Message& msg) {
    // TODO(lab01): 用 std::visit + overload{...} 对 msg 做类型分发。
    //   为四个 alternative 各写一个 lambda，分别返回对应的 Role。
    //   提示：overload 模式见 overload.hpp 和 README "C++ 新特性提示 #2"。
    (void)msg;
    return Role::System;  // placeholder —— 实现后删除
}

std::string_view to_string(Role r) {
    // TODO(lab01): 用 switch 把每个 Role 映射到 wire-format 字符串：
    //   System -> "system", User -> "user",
    //   Assistant -> "assistant", Tool -> "tool"。
    (void)r;
    return "";  // placeholder —— 实现后删除
}

}  // namespace cppagents::lab01
