# Lab 1 —— 类型已毕业到 common/。本目录现在是 tests-only。
#
# TODO(lab02): 改造本文件。
#
# 需要做的事：
#   - 移除原来的 add_library(lab01_message ...) —— Lab 1 不再自己 build library。
#   - 用 cppagents_add_gtest(...) 注册两个测试可执行文件：
#       lab01_message_test       <- SOURCES tests/message_test.cpp
#       lab01_message_json_test  <- SOURCES tests/message_json_test.cpp
#     两个都 LINKS cppagents_common
#
# 这一步证明毕业后的代码（住在 common/，命名空间 cppagents::）
# 对外部 consumer（这里就是测试本身）是完全可用的。
cppagents_add_gtest(lab01_message_test
    SOURCES tests/message_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab01_message_json_test
    SOURCES tests/message_json_test.cpp
    LINKS cppagents_common
)