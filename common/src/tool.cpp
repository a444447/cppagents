#include "cppagents/tool.hpp"

namespace cppagents {

Tool::Tool(ToolSchema schema, Callback callback) {
    // TODO(lab04-E): 初始化 TODO(lab04-1) 里你设的两个字段。
    //   可以用初始化列表（推荐），也可以函数体里赋值。
    //   提示：std::move(schema) 和 std::move(callback) 都可以，避免不必要的拷贝。
    (void)schema; (void)callback;
}

const ToolSchema& Tool::schema() const {
    // TODO(lab04-E): 返回字段引用。
    //   下面的 static 占位是为了让骨架能编过，写完真实字段后删掉。
    static const ToolSchema kEmpty;
    return kEmpty;
}

Result<std::string> Tool::invoke(const nlohmann::json& args) const {
    // TODO(lab04-E): 调你存的 callback：return callback_(args);
    (void)args;
    return Error{"not implemented", "tool", std::nullopt};
}

}  // namespace cppagents
