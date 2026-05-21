# Pulls nlohmann/json at configure time via FetchContent.
#
# TODO(lab01): 完成本文件。可以照着 cmake/FetchGoogleTest.cmake 的结构来写。
#
# 需要做的事：
#   1. include(FetchContent)
#   2. 定义一个版本变量，pin 到 v3.11.3（用 tag 保证可复现）
#   3. （可选但推荐）set(JSON_BuildTests OFF CACHE INTERNAL "")
#      —— 关掉 nlohmann/json 自带的测试套件，加快配置
#   4. FetchContent_Declare(nlohmann_json ...)
#      - GIT_REPOSITORY https://github.com/nlohmann/json.git
#      - GIT_TAG <上面的版本变量>
#      - GIT_SHALLOW TRUE
#   5. FetchContent_MakeAvailable(nlohmann_json)
#
# 完成后可用的 target 名是：nlohmann_json::nlohmann_json
include(FetchContent)
set(JSON_VERSION v3.11.3)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG ${JSON_VERSION}
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(nlohmann_json)