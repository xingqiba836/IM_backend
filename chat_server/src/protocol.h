#pragma once

#include <boost/asio.hpp>

namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;

const int MAX_LENGTH = 1024 * 2;
const int HEAD_ID_LEN = 2;
const int HEAD_DATA_LEN = 2;
const int HEAD_TOTAL_LEN = 4;

enum MsgIds {
    MSG_CHAT_LOGIN = 1005,
    MSG_CHAT_LOGIN_RSP = 1006,
    ID_SEARCH_USER_REQ = 1007,
    ID_SEARCH_USER_RSP = 1008,
    ID_ADD_FRIEND_REQ = 1009,
    ID_ADD_FRIEND_RSP = 1010,
    ID_NOTIFY_ADD_FRIEND_REQ = 1011,
    ID_AUTH_FRIEND_REQ = 1012,
    ID_AUTH_FRIEND_RSP = 1013,
    ID_NOTIFY_AUTH_FRIEND_REQ = 1014,
    ID_TEXT_CHAT_MSG_REQ = 1015,
    ID_TEXT_CHAT_MSG_RSP = 1016,
    ID_NOTIFY_TEXT_CHAT_MSG_REQ = 1017,
};
