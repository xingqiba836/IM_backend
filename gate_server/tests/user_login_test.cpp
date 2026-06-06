#include "HttpConnection.h"
#include "LogicSystem.h"
#include "const.h"
#include "error_codes.h"

#include <gtest/gtest.h>
#include <json/reader.h>

#include <memory>
#include <string>

namespace {

std::shared_ptr<HttpConnection> MakeTestConnection()
{
    net::io_context ioc;
    tcp::socket sock(ioc);
    return std::make_shared<HttpConnection>(std::move(sock));
}

} // namespace

TEST(UserLoginTest, InvalidPassword)
{
    const std::string body =
        R"({"user":"no_such_user","passwd":")" + xorString("wrongpwd") + R"("})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_login", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::PasswdInvalid);
}

TEST(UserLoginTest, LoginSuccessWhenStatusServerReady)
{
    const std::string body =
        R"({"user":"123456789","passwd":")" + xorString("123456789") + R"("})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_login", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    if (root["error"].asInt() == ErrorCodes::RPCGetFailed) {
        GTEST_SKIP() << "StatusServer not running";
    }
    if (root["error"].asInt() == ErrorCodes::PasswdInvalid) {
        GTEST_SKIP() << "test user not found in MySQL";
    }
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Success);
    EXPECT_EQ(root["user"].asString(), "123456789");
    EXPECT_GT(root["uid"].asInt(), 0);
    EXPECT_FALSE(root["token"].asString().empty());
    EXPECT_FALSE(root["host"].asString().empty());
    EXPECT_FALSE(root["port"].asString().empty());
}
