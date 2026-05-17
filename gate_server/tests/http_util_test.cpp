#include "http_util.h"

#include <gtest/gtest.h>

TEST(HttpUtilTest, PathWithoutQuery)
{
    EXPECT_EQ(RequestPath("/get_test"), "/get_test");
}

TEST(HttpUtilTest, PathStripsQueryString)
{
    EXPECT_EQ(RequestPath("/get_varifycode?x=1"), "/get_varifycode");
}

TEST(HttpUtilTest, EmptyPath)
{
    EXPECT_EQ(RequestPath(""), "");
}
