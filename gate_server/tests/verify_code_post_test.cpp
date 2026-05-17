#include "HttpConnection.h"
#include "LogicSystem.h"
#include "const.h"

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

TEST(VerifyCodePostTest, ValidEmailJson)
{
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << R"({"email":"test@example.com"})";

    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/get_varifycode", conn));

    Json::Value root;
    Json::Reader reader;
    auto body = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(body, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Success);
    EXPECT_EQ(root["email"].asString(), "test@example.com");
    EXPECT_EQ(conn->_response[http::field::content_type], "text/json");
}

TEST(VerifyCodePostTest, InvalidJsonBody)
{
    auto conn = MakeTestConnection();
    beast::ostream(conn->_request.body()) << "not-json";

    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/get_varifycode", conn));

    Json::Value root;
    Json::Reader reader;
    auto body = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(body, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Error_Json);
    EXPECT_FALSE(root.isMember("email"));
}

TEST(VerifyCodePostTest, EmptyBodyReturnsJsonError)
{
    auto conn = MakeTestConnection();

    ASSERT_TRUE(LogicSystem::GetInstance()->HandlePost("/get_varifycode", conn));

    Json::Value root;
    Json::Reader reader;
    auto body = beast::buffers_to_string(conn->_response.body().data());
    ASSERT_TRUE(reader.parse(body, root));
    EXPECT_EQ(root["error"].asInt(), ErrorCodes::Error_Json);
}
