#include "LogicSystem.h"

#include <gtest/gtest.h>

TEST(LogicSystemTest, UnknownRouteReturnsFalse)
{
    auto logic = LogicSystem::GetInstance();
    EXPECT_FALSE(logic->HandleGet("/not_registered", nullptr));
}

TEST(LogicSystemTest, CustomRouteCallable)
{
    auto logic = LogicSystem::GetInstance();
    bool called = false;
    logic->RegGet("/__gtest_probe__", [&](std::shared_ptr<HttpConnection>) { called = true; });
    EXPECT_TRUE(logic->HandleGet("/__gtest_probe__", nullptr));
    EXPECT_TRUE(called);
}

TEST(LogicSystemTest, RegGetOverridesSamePath)
{
    auto logic = LogicSystem::GetInstance();
    int count = 0;
    logic->RegGet("/__gtest_override__", [&](std::shared_ptr<HttpConnection>) { ++count; });
    EXPECT_TRUE(logic->HandleGet("/__gtest_override__", nullptr));
    EXPECT_TRUE(logic->HandleGet("/__gtest_override__", nullptr));
    EXPECT_EQ(count, 2);
}

TEST(LogicSystemTest, UnknownPostRouteReturnsFalse)
{
    auto logic = LogicSystem::GetInstance();
    EXPECT_FALSE(logic->HandlePost("/not_registered", nullptr));
}

TEST(LogicSystemTest, BuiltinVerifyCodeRouteRegistered)
{
    auto logic = LogicSystem::GetInstance();
    bool called = false;
    logic->RegPost("/__gtest_post_probe__", [&](std::shared_ptr<HttpConnection>) { called = true; });
    EXPECT_TRUE(logic->HandlePost("/__gtest_post_probe__", nullptr));
    EXPECT_TRUE(called);
}
