#include "AsioIOServicePool.h"

#include <gtest/gtest.h>

TEST(AsioIOServicePoolTest, RoundRobinDistributesIOContexts)
{
    auto pool = AsioIOServicePool::GetInstance();
    auto& io1 = pool->GetIOService();
    auto& io2 = pool->GetIOService();
    auto& io3 = pool->GetIOService();
    EXPECT_NE(&io1, &io2);
    EXPECT_EQ(&io1, &io3);
}
