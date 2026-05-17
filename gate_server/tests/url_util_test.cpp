#include "url_util.h"

#include <gtest/gtest.h>

TEST(UrlUtilTest, ToHexDigits)
{
    EXPECT_EQ(ToHex(0), '0');
    EXPECT_EQ(ToHex(9), '9');
    EXPECT_EQ(ToHex(10), 'A');
    EXPECT_EQ(ToHex(15), 'F');
}

TEST(UrlUtilTest, FromHexDigits)
{
    EXPECT_EQ(FromHex('0'), 0u);
    EXPECT_EQ(FromHex('9'), 9u);
    EXPECT_EQ(FromHex('A'), 10u);
    EXPECT_EQ(FromHex('f'), 15u);
}

TEST(UrlUtilTest, EncodeAlphanumericUnchanged)
{
    EXPECT_EQ(UrlEncode("abc123"), "abc123");
    EXPECT_EQ(UrlEncode("a-b_c.d~"), "a-b_c.d~");
}

TEST(UrlUtilTest, EncodeSpaceToPlus)
{
    EXPECT_EQ(UrlEncode("hello world"), "hello+world");
}

TEST(UrlUtilTest, EncodeSpecialChars)
{
    EXPECT_EQ(UrlEncode("a=b"), "a%3Db");
    EXPECT_EQ(UrlEncode("中文"), "%E4%B8%AD%E6%96%87");
}

TEST(UrlUtilTest, DecodePlusToSpace)
{
    EXPECT_EQ(UrlDecode("hello+world"), "hello world");
}

TEST(UrlUtilTest, DecodePercentEncoding)
{
    EXPECT_EQ(UrlDecode("a%3Db"), "a=b");
    EXPECT_EQ(UrlDecode("%E4%B8%AD%E6%96%87"), "中文");
}

TEST(UrlUtilTest, EncodeDecodeRoundTrip)
{
    const std::string raw = "key=value&foo=bar baz";
    EXPECT_EQ(UrlDecode(UrlEncode(raw)), raw);
}
