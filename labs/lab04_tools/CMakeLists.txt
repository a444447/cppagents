# Lab 4 —— tools / json schema。
#
# TODO(lab04): 注册四个 gtest 测试可执行文件。
#
# 用 cppagents_add_gtest()（在 cmake/FetchGoogleTest.cmake 里定义）：
#
#   cppagents_add_gtest(lab04_tool_schema_test
#       SOURCES tests/tool_schema_test.cpp
#       LINKS cppagents_common)
#
# 需要注册的四个：
#   lab04_tool_schema_test          SOURCES tests/tool_schema_test.cpp
#   lab04_tool_registry_test        SOURCES tests/tool_registry_test.cpp
#   lab04_read_file_tool_test       SOURCES tests/read_file_tool_test.cpp
#   lab04_chat_request_tools_test   SOURCES tests/chat_request_tools_test.cpp
#
# 四个都 LINKS cppagents_common。
#
# 本 lab 不需要自己 add_library —— 类型都住在 common/。
cppagents_add_gtest(lab04_tool_schema_test
    SOURCES tests/tool_schema_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab04_tool_registry_test
    SOURCES tests/tool_registry_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab04_read_file_tool_test
    SOURCES tests/read_file_tool_test.cpp
    LINKS cppagents_common
)
cppagents_add_gtest(lab04_chat_request_tools_test
    SOURCES tests/chat_request_tools_test.cpp
    LINKS cppagents_common
)