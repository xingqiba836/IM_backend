#include "LogicSystem.h"

#include "Defer.h"
#include "LogicNode.h"
#include "MysqlMgr.h"
#include "StatusGrpcClient.h"
#include "protocol.h"
#include "error_codes.h"

#include <iostream>
#include <json/reader.h>
#include <json/value.h>
#include <utility>

LogicSystem::LogicSystem() : _b_stop(false)
{
    RegisterCallBacks();
    _worker_thread = std::thread(&LogicSystem::DealMsg, this);
}

LogicSystem::~LogicSystem()
{
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _b_stop = true;
    }
    _consume.notify_one();
    if (_worker_thread.joinable()) {
        _worker_thread.join();
    }
}

void LogicSystem::RegisterCallBacks()
{
    _fun_callbacks[MSG_CHAT_LOGIN] = std::bind(&LogicSystem::LoginHandler, this,
                                               std::placeholders::_1, std::placeholders::_2,
                                               std::placeholders::_3);
}

void LogicSystem::PostMsgToQue(std::shared_ptr<LogicNode> msg)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _msg_que.push(std::move(msg));
    _consume.notify_one();
}

void LogicSystem::DealMsg()
{
    while (true) {
        std::shared_ptr<LogicNode> msg_node;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _consume.wait(lock, [this]() { return !_msg_que.empty() || _b_stop; });
            if (_b_stop) {
                break;
            }
            msg_node = _msg_que.front();
            _msg_que.pop();
        }

        auto session = msg_node->_session;
        auto recvnode = msg_node->_recvnode;
        auto msg_id = recvnode->_msg_id;
        std::string msg_data(recvnode->_data, recvnode->_total_len);

        auto it = _fun_callbacks.find(msg_id);
        if (it != _fun_callbacks.end()) {
            it->second(session, msg_id, msg_data);
        } else {
            std::cout << "no handler for msg_id " << msg_id << std::endl;
        }
    }
}

void LogicSystem::LoginHandler(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                               const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);
    auto uid = root["uid"].asInt();
    std::cout << "user login uid is " << uid << " user token is " << root["token"].asString()
              << std::endl;

    Json::Value rtvalue;
    Defer defer([&rtvalue, session]() {
        std::string return_str = rtvalue.toStyledString();
        session->Send(return_str, MSG_CHAT_LOGIN_RSP);
    });

    auto rsp = StatusGrpcClient::GetInstance()->Login(uid, root["token"].asString());
    rtvalue["error"] = rsp.error();
    if (rsp.error() != ErrorCodes::Success) {
        return;
    }

    std::shared_ptr<UserInfo> user_info;
    auto find_iter = _users.find(uid);
    if (find_iter == _users.end()) {
        user_info = MysqlMgr::GetInstance()->GetUser(uid);
        if (user_info == nullptr) {
            rtvalue["error"] = ErrorCodes::UidInvalid;
            return;
        }
        _users[uid] = user_info;
    } else {
        user_info = find_iter->second;
    }

    rtvalue["uid"] = uid;
    rtvalue["token"] = rsp.token();
    rtvalue["name"] = user_info->name;
}
