# Lab 3 — HTTP 客户端 + DeepSeek 一次性 API 调用。
#
# TODO(lab03): 完成本文件。
#
# 需要做的事：
#
#   1. 注册两个 gtest 测试可执行文件（用 cppagents_add_gtest）：
#        lab03_result_test           SOURCES tests/result_test.cpp
#        lab03_deepseek_client_test  SOURCES tests/deepseek_client_test.cpp
#      两个都 LINKS cppagents_common
#
#      注意 tests/deepseek_client_test.cpp 用到 tests/fake_http_client.hpp，
#      需要让测试 target 看到 tests/ 目录。最简单的做法是：
#        target_include_directories(lab03_deepseek_client_test PRIVATE tests)
#      （cppagents_add_gtest 没有这个参数，自己 add 一行就行）
#
#   2. 注册一个普通可执行文件 chat_demo（e2e 用，源文件 src/chat_demo.cpp）：
#        add_executable(lab03_chat_demo src/chat_demo.cpp)
#        target_link_libraries(lab03_chat_demo PRIVATE cppagents_common)
#        target_compile_features(lab03_chat_demo PRIVATE cxx_std_20)
#
#   3. 注册 Python e2e 测试（用 add_test，让 ctest 也能跑）：
#        find_package(Python3 REQUIRED COMPONENTS Interpreter)
#        add_test(
#            NAME lab03_e2e
#            COMMAND ${Python3_EXECUTABLE} -m pytest -q
#                    ${CMAKE_CURRENT_SOURCE_DIR}/e2e/test_chat.py
#        )
#        set_tests_properties(lab03_e2e PROPERTIES
#            ENVIRONMENT "LAB03_CHAT_DEMO=$<TARGET_FILE:lab03_chat_demo>")
#
#      Python3 也可以放在 lab 局部，不必侵入到顶层 / common。

cppagents_add_gtest(lab03_result_test
    SOURCES tests/result_test.cpp
    LINKS cppagents_common
)

cppagents_add_gtest(lab03_deepseek_client_test
    SOURCES tests/deepseek_client_test.cpp
    LINKS cppagents_common
)

target_include_directories(lab03_deepseek_client_test PRIVATE tests)

add_executable(lab03_chat_demo src/chat_demo.cpp)
target_link_libraries(lab03_chat_demo PRIVATE cppagents_common)
target_compile_features(lab03_chat_demo PRIVATE cxx_std_20)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(
    NAME lab03_e2e
    COMMAND ${Python3_EXECUTABLE} -m pytest -q
            ${CMAKE_CURRENT_SOURCE_DIR}/e2e/test_chat.py
)
set_tests_properties(lab03_e2e PROPERTIES
    ENVIRONMENT "LAB03_CHAT_DEMO=$<TARGET_FILE:lab03_chat_demo>")