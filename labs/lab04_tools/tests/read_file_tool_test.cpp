#include <gtest/gtest.h>

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "cppagents/result.hpp"
#include "cppagents/tool_registry.hpp"
#include "cppagents/tools/read_file.hpp"

using namespace cppagents;
using nlohmann::json;

namespace {

// Write a temp file in the test's working directory; clean up via fixture.
class ReadFileFixture : public ::testing::Test {
protected:
    std::filesystem::path tmp_path;
    std::filesystem::path dir_path;

    void SetUp() override {
        tmp_path = std::filesystem::temp_directory_path() / "cppagents_lab04_read_file.txt";
        std::ofstream f{tmp_path};
        f << "hello from disk";
        f.close();

        dir_path = std::filesystem::temp_directory_path() / "cppagents_lab04_dir";
        std::filesystem::create_directories(dir_path);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(tmp_path, ec);
        std::filesystem::remove_all(dir_path, ec);
    }
};

}  // namespace

TEST_F(ReadFileFixture, ReadsExistingFile) {
    auto r = tools::read_file_impl(tmp_path.string());
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;
    EXPECT_EQ(get_value(r), "hello from disk");
}

TEST_F(ReadFileFixture, MissingFileReturnsError) {
    auto r = tools::read_file_impl("/definitely/not/here/abc123.txt");
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "tool");
}

TEST_F(ReadFileFixture, DirectoryPathReturnsError) {
    auto r = tools::read_file_impl(dir_path.string());
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).category, "tool");
    EXPECT_NE(get_error(r).message.find("not a regular file"), std::string::npos);
}

TEST_F(ReadFileFixture, DispatchThroughRegistry) {
    ToolRegistry reg;
    tools::register_read_file(reg);

    auto r = reg.dispatch("read_file", json{{"path", tmp_path.string()}});
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;
    EXPECT_EQ(get_value(r), "hello from disk");
}

TEST_F(ReadFileFixture, RegistryParsesArgsViaFromJson) {
    // 关键路径：read_file 的 Args 类型是 ReadFileArgs，
    // 命中 register_tool 模板的 if constexpr 'else' 分支（args.get<Args>()）。
    // 这个测试是 lab04-A else 分支的回归保障。
    ToolRegistry reg;
    tools::register_read_file(reg);

    auto r = reg.dispatch("read_file", json{{"path", tmp_path.string()}});
    ASSERT_TRUE(is_ok(r)) << get_error(r).message;
}
