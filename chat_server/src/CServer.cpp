#include "CServer.h"

#include "AsioIOServicePool.h"
#include "CSession.h"
#include "ConfigMgr.h"
#include "RedisMgr.h"
#include "UserMgr.h"
#include "const.h"

#include <chrono>
#include <ctime>
#include <iostream>
#include <utility>
#include <vector>

CServer::CServer(boost::asio::io_context& io_context, short port)
    : _io_context(io_context), _port(port), _acceptor(io_context, tcp::endpoint(tcp::v4(), port)),
      _timer(io_context)
{
    std::cout << "Server start success, listen on port : " << _port << std::endl;
    StartAccept();
    _timer.expires_after(std::chrono::seconds(HEARTBEAT_CHECK_SEC));
    _timer.async_wait([this](boost::system::error_code ec) { on_timer(ec); });
}

void CServer::StartAccept()
{
    auto& io_context = AsioIOServicePool::GetInstance()->GetIOService();
    std::shared_ptr<CSession> new_session = std::make_shared<CSession>(io_context, this);
    _acceptor.async_accept(new_session->GetSocket(),
                           std::bind(&CServer::HandleAccept, this, new_session, std::placeholders::_1));
}

void CServer::HandleAccept(std::shared_ptr<CSession> new_session,
                           const boost::system::error_code& error)
{
    if (!error) {
        new_session->Start();
        std::lock_guard<std::mutex> lock(_mutex);
        _sessions.insert(std::make_pair(new_session->GetUuid(), new_session));
    } else {
        std::cout << "session accept failed, error is " << error.message() << std::endl;
    }

    StartAccept();
}

void CServer::ClearSession(const std::string& uuid)
{
    std::lock_guard<std::mutex> lock(_mutex);
    auto it = _sessions.find(uuid);
    if (it == _sessions.end()) {
        return;
    }

    int uid = it->second->GetUserId();
    if (uid != 0) {
        auto cur = UserMgr::GetInstance()->GetSession(uid);
        if (cur && cur->GetUuid() == uuid) {
            UserMgr::GetInstance()->RmvUserSession(uid);
        }
    }
    _sessions.erase(it);
}

bool CServer::CheckValid(const std::string& uuid)
{
    std::lock_guard<std::mutex> lock(_mutex);
    return _sessions.find(uuid) != _sessions.end();
}

void CServer::on_timer(const boost::system::error_code& ec)
{
    if (ec) {
        return;
    }

    std::vector<std::shared_ptr<CSession>> expired_sessions;
    int session_count = 0;
    {
        std::lock_guard<std::mutex> lock(_mutex);
        std::time_t now = std::time(nullptr);
        for (auto& kv : _sessions) {
            if (kv.second->IsHeartbeatExpired(now)) {
                kv.second->Close();
                expired_sessions.push_back(kv.second);
                continue;
            }
            session_count++;
        }
    }

    auto self_name = ConfigMgr::Inst()["SelfServer"]["Name"];
    if (!self_name.empty()) {
        RedisMgr::GetInstance()->HSet(LOGIN_COUNT, self_name, std::to_string(session_count));
    }

    for (auto& session : expired_sessions) {
        session->DealExceptionSession();
    }

    _timer.expires_after(std::chrono::seconds(HEARTBEAT_CHECK_SEC));
    _timer.async_wait([this](boost::system::error_code wait_ec) { on_timer(wait_ec); });
}
