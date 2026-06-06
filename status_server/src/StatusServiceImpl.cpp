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
    return Status::OK;
}
