#pragma once

#include "const.h"

#include <gtest/gtest_prod.h>

#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>

class LogicSystem;

class HttpConnection : public std::enable_shared_from_this<HttpConnection> {
    friend class LogicSystem;
    FRIEND_TEST(VerifyCodePostTest, ValidEmailJson);
    FRIEND_TEST(VerifyCodePostTest, InvalidJsonBody);
    FRIEND_TEST(VerifyCodePostTest, EmptyBodyReturnsJsonError);
    FRIEND_TEST(UserRegisterTest, PasswordMismatch);
    FRIEND_TEST(UserRegisterTest, VerifyExpiredWithoutRedis);
    FRIEND_TEST(UserRegisterTest, RegisterSuccessWhenRedisAndMysqlReady);
    FRIEND_TEST(ResetPwdTest, EmailNotMatchWhenUserUnknown);
    FRIEND_TEST(ResetPwdTest, VerifyCodeMismatch);
    FRIEND_TEST(ResetPwdTest, ResetSuccessWhenUserExists);
    FRIEND_TEST(UserLoginTest, InvalidPassword);
    FRIEND_TEST(UserLoginTest, LoginSuccessWhenStatusServerReady);

public:
    explicit HttpConnection(boost::asio::io_context& ioc);
    explicit HttpConnection(tcp::socket socket);
    void Start();

    tcp::socket& GetSocket() { return _socket; }

    std::string _get_url;
    std::unordered_map<std::string, std::string> _get_params;

private:
    void PreParseGetParam();
    void CheckDeadline();
    void WriteResponse();
    void HandleReq();

    tcp::socket _socket;
    beast::flat_buffer _buffer{8192};
    http::request<http::dynamic_body> _request;
    http::response<http::dynamic_body> _response;
    net::steady_timer deadline_{_socket.get_executor(), std::chrono::seconds(60)};
};
