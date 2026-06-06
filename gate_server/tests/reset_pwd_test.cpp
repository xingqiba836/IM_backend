#include "HttpConnection.h"
#include "LogicSystem.h"
#include "MysqlMgr.h"
#include "RedisMgr.h"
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

TEST(ResetPwdTest, EmailNotMatchWhenUserUnknown)
{
    const std::string email = "reset_unknown@example.com";
    const std::string code = "1111";
    auto redis = RedisMgr::GetInstance();
    ASSERT_TRUE(redis->SetEx(CODEPREFIX + email, code, 180));

    const std::string body =
        R"({"user":"no_such_user","email":")" + email +
        R"(","passwd":")" + xorString("newpwd123") + R"(","varifycode":")" + code + R"("})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/reset_pwd", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::EmailNotMatch);

    redis->Del(CODEPREFIX + email);
}

TEST(ResetPwdTest, VerifyCodeMismatch)
{
    const std::string email = "reset_mismatch@example.com";
    auto redis = RedisMgr::GetInstance();
    ASSERT_TRUE(redis->SetEx(CODEPREFIX + email, "aaaa", 180));

    const std::string body =
        R"({"user":"someone","email":")" + email +
        R"(","passwd":")" + xorString("newpwd123") + R"(","varifycode":"bbbb"})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/reset_pwd", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::VarifyCodeErr);

    redis->Del(CODEPREFIX + email);
}

TEST(ResetPwdTest, ResetSuccessWhenUserExists)
{
    const std::string user = "reset_pwd_test_user";
    const std::string email = "reset_pwd_test@example.com";
    const std::string code = "9999";
    auto redis = RedisMgr::GetInstance();

    {
        ASSERT_TRUE(redis->SetEx(CODEPREFIX + email, "regcode", 180));
        const std::string reg_body =
            R"({"user":")" + user + R"(","email":")" + email +
            R"(","passwd":"oldpwd123","confirm":"oldpwd123","varifycode":"regcode"})";
        auto reg_conn = MakeTestConnection();
        beast::ostream(reg_conn->_request.body()) << reg_body;
        ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_register", reg_conn));
        redis->Del(CODEPREFIX + email);
    }

    ASSERT_TRUE(MysqlMgr::GetInstance()->UpdatePwd(user, "oldpwd123"));

    ASSERT_TRUE(redis->SetEx(CODEPREFIX + email, code, 180));
    const std::string body =
        R"({"user":")" + user + R"(","email":")" + email +
        R"(","passwd":")" + xorString("newpwd456") + R"(","varifycode":")" + code + R"("})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/reset_pwd", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Success);
    EXPECT_EQ(root["email"].asString(), email);
    EXPECT_EQ(root["user"].asString(), user);
    EXPECT_EQ(root["passwd"].asString(), "newpwd456");

    redis->Del(CODEPREFIX + email);
}
