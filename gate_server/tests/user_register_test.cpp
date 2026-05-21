#include "HttpConnection.h"
#include "LogicSystem.h"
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

TEST(UserRegisterTest, PasswordMismatch)
{
    const std::string body = R"({"user":"u1","email":"e1@test.com","passwd":"a","confirm":"b","varifycode":"1234"})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_register", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::PasswdErr);
}

TEST(UserRegisterTest, VerifyExpiredWithoutRedis)
{
    const std::string body =
        R"({"user":"u2","email":"noreply@example.com","passwd":"pwd","confirm":"pwd","varifycode":"1234"})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_register", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::VarifyExpired);
}

TEST(UserRegisterTest, RegisterSuccessWhenRedisAndMysqlReady)
{
    const std::string email = "register_test@example.com";
    const std::string code = "5678";
    auto redis = RedisMgr::GetInstance();
    ASSERT_TRUE(redis->SetEx(CODEPREFIX + email, code, 180));

    const std::string body =
        R"({"user":"register_test_user","email":")" + email +
        R"(","passwd":"pwd123","confirm":"pwd123","varifycode":")" + code + R"("})";
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << body;
    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/user_register", conn));

    Json::Value root;
    Json::Reader reader;
    auto resp = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(resp, root));
    if (root["error"].asInt() == ErrorCodes::UserExist) {
        GTEST_SKIP() << "user already exists in MySQL";
    }
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Success);
    EXPECT_GT(root["uid"].asInt(), 0);
    EXPECT_EQ(root["email"].asString(), email);

    redis->Del(CODEPREFIX + email);
}
