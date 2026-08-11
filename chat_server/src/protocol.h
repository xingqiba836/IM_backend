#pragma once

#include <boost/asio.hpp>

namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

const int MAX_LENGTH = 1024 * 2;
const int HEAD_ID_LEN = 2;
const int HEAD_DATA_LEN = 2;
const int HEAD_TOTAL_LEN = 4;

const short MSG_CHAT_LOGIN = 1005;
const short MSG_CHAT_LOGIN_RSP = 1006;
