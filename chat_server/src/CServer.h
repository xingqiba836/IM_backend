#pragma once

#include "protocol.h"

#include <boost/asio.hpp>
#include <map>
#include <memory>
#include <mutex>
#include <string>

class CSession;

class CServer {
public:
    CServer(boost::asio::io_context& io_context, short port);
    ~CServer() = default;

    void ClearSession(const std::string& uuid);

private:
    void HandleAccept(std::shared_ptr<CSession> new_session,
                      const boost::system::error_code& error);
    void StartAccept();

    boost::asio::io_context& _io_context;
    short _port = 0;
    tcp::acceptor _acceptor;
    std::map<std::string, std::shared_ptr<CSession>> _sessions;
    std::mutex _mutex;
};
