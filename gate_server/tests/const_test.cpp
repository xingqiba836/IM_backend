#include "error_codes.h"

#include <gtest/gtest.h>

TEST(ErrorCodesTest, EnumValues)
{
    EXPECT_EQ(ErrorCodes::Success, 0);
    EXPECT_EQ(ErrorCodes::Error_Json, 1001);
    EXPECT_EQ(ErrorCodes::RPCFailed, 1002);
    EXPECT_EQ(ErrorCodes::VarifyExpired, 1003);
    EXPECT_EQ(ErrorCodes::VarifyCodeErr, 1004);
    EXPECT_EQ(ErrorCodes::UserExist, 1005);
    EXPECT_EQ(ErrorCodes::PasswdErr, 1006);
}
