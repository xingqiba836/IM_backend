#pragma once

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <boost/beast/http.hpp>
#include "error_codes.h"

#include <json/json.h>
#include <json/reader.h>
#include <json/value.h>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

const std::string CODEPREFIX = "email_varify_code_";

struct UserInfo {
    std::string name;
    std::string email;
    std::string pwd;
    int uid = 0;
};

std::string xorString(const std::string& input);
