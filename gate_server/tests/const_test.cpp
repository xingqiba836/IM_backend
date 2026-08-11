#include "error_codes.h"
#include "const.h"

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
    EXPECT_EQ(ErrorCodes::EmailNotMatch, 1007);
    EXPECT_EQ(ErrorCodes::PasswdUpFailed, 1008);
    EXPECT_EQ(ErrorCodes::PasswdInvalid, 1009);
    EXPECT_EQ(ErrorCodes::RPCGetFailed, 1010);
    EXPECT_EQ(ErrorCodes::UidInvalid, 1011);
    EXPECT_EQ(ErrorCodes::TokenInvalid, 1012);
}

TEST(XorStringTest, DoubleXorRestoresOriginal)
{
    const std::string plain = "123456789";
    EXPECT_EQ(xorString(xorString(plain)), plain);
}
