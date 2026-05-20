#include "RedisMgr.h"

#include <gtest/gtest.h>

TEST(RedisMgrTest, BasicOperations)
{
    auto mgr = RedisMgr::GetInstance();
    ASSERT_TRUE(mgr->Set("blogwebsite", "llfc.club"));

    std::string value;
    ASSERT_TRUE(mgr->Get("blogwebsite", value));
    EXPECT_EQ(value, "llfc.club");
    EXPECT_FALSE(mgr->Get("nonekey", value));

    ASSERT_TRUE(mgr->HSet("bloginfo", "blogwebsite", "llfc.club"));
    EXPECT_EQ(mgr->HGet("bloginfo", "blogwebsite"), "llfc.club");
    ASSERT_TRUE(mgr->ExistsKey("bloginfo"));
    ASSERT_TRUE(mgr->Del("bloginfo"));
    EXPECT_FALSE(mgr->ExistsKey("bloginfo"));

    ASSERT_TRUE(mgr->LPush("lpushkey1", "lpushvalue1"));
    ASSERT_TRUE(mgr->LPush("lpushkey1", "lpushvalue2"));
    ASSERT_TRUE(mgr->LPush("lpushkey1", "lpushvalue3"));
    ASSERT_TRUE(mgr->RPop("lpushkey1", value));
    ASSERT_TRUE(mgr->RPop("lpushkey1", value));
    ASSERT_TRUE(mgr->LPop("lpushkey1", value));
    EXPECT_FALSE(mgr->LPop("lpushkey2", value));

    mgr->Del("blogwebsite");
}

TEST(RedisMgrTest, SetExExpiresKey)
{
    auto mgr = RedisMgr::GetInstance();
    const std::string key = "day09_setex_test";
    ASSERT_TRUE(mgr->SetEx(key, "code123", 180));
    std::string value;
    ASSERT_TRUE(mgr->Get(key, value));
    EXPECT_EQ(value, "code123");
    mgr->Del(key);
}
