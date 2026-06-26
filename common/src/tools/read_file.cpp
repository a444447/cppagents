#include "cppagents/tools/read_file.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>

namespace cppagents::tools {

ToolSchema read_file_schema() {
    // TODO(lab04-G): 返回一个 ToolSchema：
    //   name = "read_file"
    //   description = "Read the contents of a text file from disk."
    //   properties: "path" → {type="string", description="absolute or relative file path"}
    //   required: ["path"]
    ToolSchema schema;
    schema.name = "read_file";
    schema.description = "Read the contents of a text file from disk.";
    schema.properties["path"] = ToolProperty{
        .type = "string",
        .description = "absolute or relative file path"
    };
    schema.required.push_back("path");
    return schema;
}

Result<std::string> read_file_impl(const std::string& path) {
    // TODO(lab04-H): 三步：
    //   (1) std::filesystem::path p{path};
    //       if (!std::filesystem::exists(p)) return Error{
    //           .message = "file not found: " + path, .category = "tool"
    //       };
    //   (2) if (!std::filesystem::is_regular_file(p)) return Error{
    //           .message = "not a regular file: " + path, .category = "tool"
    //       };
    //   (3) std::ifstream f{p};
    //       if (!f) return Error{.message="open failed: " + path, .category="tool"};
    //       std::ostringstream ss;
    //       ss << f.rdbuf();
    //       return ss.str();
    std::filesystem::path p{path};
    if (!std::filesystem::exists(p)) {
        return Error{
            .message = "file not found: " + path,
            .category = "tool"
        };
    }
    if (!std::filesystem::is_regular_file(p)) {
        return Error{
            .message = "not a regular file: " + path,
            .category = "tool"
        };
    }
    std::ifstream f{p};
    if (!f) {
        return Error{
            .message = "open failed: " + path,
            .category = "tool"
        };
    }
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

void register_read_file(ToolRegistry& reg) {
    // TODO(lab04-I): 一行注册。
    //   reg.register_tool<ReadFileArgs>(
    //       read_file_schema(),
    //       [](const ReadFileArgs& a) { return read_file_impl(a.path); });
    reg.register_tool<ReadFileArgs>(
        read_file_schema(),
        [](const ReadFileArgs& a) { return read_file_impl(a.path); });
}

}  // namespace cppagents::tools
