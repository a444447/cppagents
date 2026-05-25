# Lab 1 — Message types & std::variant
#
# TODO(lab01): 完成本 lab 的构建脚本。可参考 labs/lab00_skeleton/CMakeLists.txt。
#
# 需要做的事：
#   1. add_library(lab01_message ...) —— 列入两个源文件：
#        src/message.cpp
#        src/message_json.cpp
#
#   2. target_include_directories(lab01_message PUBLIC include)
#
#   3. target_compile_features(lab01_message PUBLIC cxx_std_20)
#
#   4. target_link_libraries(lab01_message PUBLIC nlohmann_json::nlohmann_json)
#      —— 领域类型本身不依赖 json，但 message_json.cpp 依赖；整个 library
#         一起编译，所以把 nlohmann_json link 在 library 上即可。
#
#   5. 用 cppagents_add_gtest(...)（定义在 cmake/FetchGoogleTest.cmake）注册
#      两个测试可执行文件：
#        lab01_message_test       <- SOURCES tests/message_test.cpp
#        lab01_message_json_test  <- SOURCES tests/message_json_test.cpp
#      两个都要 LINKS lab01_message
#
# 另外别忘了按 plan Task 2 修改顶层 CMakeLists.txt：
#   - 加 include(FetchJson)
#   - 把 lab01_message_variant 加进 ALL_LABS

add_library(lab01_message src/message.cpp src/message_json.cpp)
target_include_directories(lab01_message PUBLIC include)
target_compile_features(lab01_message PUBLIC cxx_std_20)
target_link_libraries(lab01_message PUBLIC nlohmann_json::nlohmann_json)

cppagents_add_gtest(lab01_message_test
    SOURCES tests/message_test.cpp
    LINKS lab01_message
    )

cppagents_add_gtest(lab01_message_json_test
    SOURCES tests/message_json_test.cpp
    LINKS lab01_message
    )
