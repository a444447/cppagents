# common —— 跨 lab 共享的核心库（cppagents_common）。
#
# TODO(lab02): 完成本文件。
#
# 需要做的事：
#   1. add_library(cppagents_common ...)
#      —— 列入 src/ 下的源文件：
#           src/message.cpp
#           src/message_json.cpp
#           src/chat_json.cpp     (Lab 2 新增)
#
#   2. 给 library 起一个带命名空间的 alias，方便外部 link 时写得更可读：
#        add_library(cppagents::common ALIAS cppagents_common)
#
#   3. target_include_directories(cppagents_common PUBLIC include)
#      —— PUBLIC：下游 link 它的 target 也能找到 cppagents/*.hpp。
#
#   4. target_compile_features(cppagents_common PUBLIC cxx_std_20)
#
#   5. target_link_libraries(cppagents_common PUBLIC
#        nlohmann_json::nlohmann_json)
#      —— PUBLIC 是因为我们的 message_json.hpp 头文件本身就 include 了
#         <nlohmann/json.hpp>，下游也需要看到 json 头。
find_package(CURL REQUIRED)
add_library(cppagents_common src/message.cpp src/message_json.cpp src/chat_json.cpp src/deepseek.cpp src/http_curl.cpp
            src/tools/echo.cpp src/tools/read_file.cpp src/tool_json.cpp src/tool_registry.cpp src/tool.cpp
            )
add_library(cppagents::common ALIAS cppagents_common)
target_include_directories(cppagents_common PUBLIC include)
target_compile_features(cppagents_common PUBLIC cxx_std_20)
target_link_libraries(cppagents_common PUBLIC
    nlohmann_json::nlohmann_json CURL::libcurl)