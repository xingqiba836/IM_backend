#include "StatusServiceImpl.h"

#include "ConfigMgr.h"
#include "error_codes.h"

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <iostream>

namespace {

std::string GenerateUniqueString()
{
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    return boost::uuids::to_string(uuid);
}

} // namespace

StatusServiceImpl::StatusServiceImpl() : _server_index(0)
{
    auto& cfg = ConfigMgr::Inst();
    ChatServer server;
    server.host = cfg["ChatServer1"]["Host"];
    server.port = cfg["ChatServer1"]["Port"];
    if (!server.host.empty() && !server.port.empty()) {
        _servers.push_back(server);
    }

    server.host = cfg["ChatServer2"]["Host"];
    server.port = cfg["ChatServer2"]["Port"];
    if (!server.host.empty() && !server.port.empty()) {
        _servers.push_back(server);
    }

    if (_servers.empty()) {
        server.host = "127.0.0.1";
        server.port = "8090";
        _servers.push_back(server);
    }
}

void StatusServiceImpl::InsertToken(int uid, const std::string& token)
{
    std::lock_guard<std::mutex> guard(_token_mtx);
    _tokens[uid] = token;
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
    auto& server = _servers[_server_index];
    _server_index = (_server_index + 1) % static_cast<int>(_servers.size());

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
