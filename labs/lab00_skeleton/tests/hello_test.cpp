#include <gtest/gtest.h>

#include "cppagents/lab00/hello.hpp"

TEST(Lab00Hello, GreetsByName) {
    EXPECT_EQ(cppagents::lab00::greet("World"), "Hello, World!");
}

TEST(Lab00Hello, GreetsEmptyName) {
    EXPECT_EQ(cppagents::lab00::greet(""), "Hello, !");
}

TEST(Lab00Hello, GreetsUnicodeName) {
    EXPECT_EQ(cppagents::lab00::greet("世界"), "Hello, 世界!");
}
