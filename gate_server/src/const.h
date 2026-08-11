#pragma once

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <boost/beast/http.hpp>
#include "error_codes.h"

#include <json/json.h>
#include <json/reader.h>
#include <json/value.h>

#include <string>

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

const std::string CODEPREFIX = "email_varify_code_";
const std::string USERTOKENPREFIX = "utoken_";
const std::string USERIPPREFIX = "uip_";
const std::string USER_BASE_INFO = "ubase_";
const std::string LOGIN_COUNT = "logincount";

struct UserInfo {
    std::string name;
    std::string email;
    std::string pwd;
    std::string nick;
    std::string desc;
    std::string icon;
    std::string back;
    int uid = 0;
    int sex = 0;
};

struct ApplyInfo {
    int _uid = 0;
    std::string _name;
    std::string _desc;
    std::string _icon;
    std::string _nick;
    int _sex = 0;
    int _status = 0;

    ApplyInfo(int uid, std::string name, std::string desc, std::string icon, std::string nick, int sex,
              int status)
        : _uid(uid), _name(std::move(name)), _desc(std::move(desc)), _icon(std::move(icon)),
          _nick(std::move(nick)), _sex(sex), _status(status)
    {
    }
};

std::string xorString(const std::string& input);
