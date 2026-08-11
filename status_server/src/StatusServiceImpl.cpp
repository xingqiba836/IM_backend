#include "StatusServiceImpl.h"

#include "ConfigMgr.h"
#include "RedisMgr.h"
#include "const.h"
#include "error_codes.h"

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <climits>
#include <iostream>
#include <sstream>

namespace {

std::string GenerateUniqueString()
{
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    return boost::uuids::to_string(uuid);
}

} // namespace

StatusServiceImpl::StatusServiceImpl()
{
    auto& cfg = ConfigMgr::Inst();
    std::string names = cfg["chatservers"]["Name"];
    if (names.empty()) {
        // fallback to ChatServer1/2
        ChatServer s1;
        s1.name = "chatserver1";
        s1.host = cfg["ChatServer1"]["Host"];
        s1.port = cfg["ChatServer1"]["Port"];
        if (!s1.host.empty() && !s1.port.empty()) {
            _servers[s1.name] = s1;
        }
        ChatServer s2;
        s2.name = "chatserver2";
        s2.host = cfg["ChatServer2"]["Host"];
        s2.port = cfg["ChatServer2"]["Port"];
        if (!s2.host.empty() && !s2.port.empty()) {
            _servers[s2.name] = s2;
        }
    } else {
        std::stringstream ss(names);
        std::string name;
        while (std::getline(ss, name, ',')) {
            if (name.empty()) {
                continue;
            }
            ChatServer server;
            server.name = cfg[name]["Name"].empty() ? name : cfg[name]["Name"];
            server.host = cfg[name]["Host"];
            server.port = cfg[name]["Port"];
            if (!server.host.empty() && !server.port.empty()) {
                _servers[server.name] = server;
            }
        }
    }

    if (_servers.empty()) {
        ChatServer server;
        server.name = "chatserver1";
        server.host = "127.0.0.1";
        server.port = "8090";
        _servers[server.name] = server;
    }
}

void StatusServiceImpl::InsertToken(int uid, const std::string& token)
{
    {
        std::lock_guard<std::mutex> guard(_token_mtx);
        _tokens[uid] = token;
    }
    RedisMgr::GetInstance()->Set(USERTOKENPREFIX + std::to_string(uid), token);
}

ChatServer StatusServiceImpl::getChatServer()
{
    std::lock_guard<std::mutex> guard(_server_mtx);
    auto minServer = _servers.begin()->second;
    auto count_str = RedisMgr::GetInstance()->HGet(LOGIN_COUNT, minServer.name);
    if (count_str.empty()) {
        minServer.con_count = INT_MAX;
    } else {
        minServer.con_count = std::stoi(count_str);
    }

    for (auto& server : _servers) {
        if (server.second.name == minServer.name) {
            continue;
        }
        auto cs = RedisMgr::GetInstance()->HGet(LOGIN_COUNT, server.second.name);
        if (cs.empty()) {
            server.second.con_count = INT_MAX;
        } else {
            server.second.con_count = std::stoi(cs);
        }
        if (server.second.con_count < minServer.con_count) {
            minServer = server.second;
        }
    }
    return minServer;
}

Status StatusServiceImpl::GetChatServer(ServerContext* /*context*/,
                                        const GetChatServerReq* request,
                                        GetChatServerRsp* reply)
{
    if (_servers.empty()) {
        reply->set_error(ErrorCodes::RPCFailed);
        return Status::OK;
    }

    std::cout << "status server received uid: " << request->uid() << std::endl;
    const auto& server = getChatServer();
    reply->set_host(server.host);
    reply->set_port(server.port);
    reply->set_token(GenerateUniqueString());
    reply->set_error(ErrorCodes::Success);
    InsertToken(request->uid(), reply->token());
    return Status::OK;
}

Status StatusServiceImpl::Login(ServerContext* /*context*/, const LoginReq* request,
                                LoginRsp* reply)
{
    auto uid = request->uid();
    auto token = request->token();

    std::string redis_token;
    if (RedisMgr::GetInstance()->Get(USERTOKENPREFIX + std::to_string(uid), redis_token) &&
        redis_token == token) {
        reply->set_error(ErrorCodes::Success);
        reply->set_uid(uid);
        reply->set_token(token);
        return Status::OK;
    }

    std::lock_guard<std::mutex> guard(_token_mtx);
    auto iter = _tokens.find(uid);
    if (iter == _tokens.end()) {
        reply->set_error(ErrorCodes::UidInvalid);
        return Status::OK;
    }
    if (iter->second != token) {
        reply->set_error(ErrorCodes::TokenInvalid);
        return Status::OK;
    }

    reply->set_error(ErrorCodes::Success);
    reply->set_uid(uid);
    reply->set_token(token);
    return Status::OK;
}
