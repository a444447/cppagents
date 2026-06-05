#include <gtest/gtest.h>

#include <string>

#include "cppagents/result.hpp"

using namespace cppagents;

TEST(Lab03Result, OkVariant) {
    Result<std::string> r = std::string{"hello"};
    ASSERT_TRUE(is_ok(r));
    EXPECT_EQ(get_value(r), "hello");
}

TEST(Lab03Result, ErrorVariant) {
    Result<std::string> r = Error{"boom", "network", std::nullopt};
    ASSERT_FALSE(is_ok(r));
    EXPECT_EQ(get_error(r).message, "boom");
    EXPECT_EQ(get_error(r).category, "network");
    EXPECT_FALSE(get_error(r).http_status.has_value());
}

TEST(Lab03Result, ErrorWithStatus) {
    Result<int> r = Error{"server", "http", 500};
    ASSERT_FALSE(is_ok(r));
    ASSERT_TRUE(get_error(r).http_status.has_value());
    EXPECT_EQ(*get_error(r).http_status, 500);
}
