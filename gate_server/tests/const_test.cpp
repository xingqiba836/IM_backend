#include "error_codes.h"

#include <gtest/gtest.h>

TEST(ErrorCodesTest, EnumValues)
{
    EXPECT_EQ(ErrorCodes::Success, 0);
    EXPECT_EQ(ErrorCodes::Error_Json, 1001);
    EXPECT_EQ(ErrorCodes::RPCFailed, 1002);
}
