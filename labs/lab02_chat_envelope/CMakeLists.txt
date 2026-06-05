# Lab 2 —— chat completion 完整封装。
#
# TODO(lab02): 完成本 lab 的构建脚本。
#
# 需要做的事：
#   1. 用 cppagents_add_gtest(...) 注册两个测试可执行文件：
#        lab02_chat_request_test   <- SOURCES tests/chat_request_test.cpp
#        lab02_chat_response_test  <- SOURCES tests/chat_response_test.cpp
#      两个都 LINKS cppagents_common
#
# 注意：本 lab 不需要自己 add_library —— 类型本身住在 common/。
cppagents_add_gtest(lab02_chat_request_test
    SOURCES tests/chat_request_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab02_chat_response_test
    SOURCES tests/chat_response_test.cpp
    LINKS cppagents_common
)