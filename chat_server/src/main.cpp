#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigMgr.h"
#include "LogicSystem.h"
#include "MysqlMgr.h"
#include "StatusGrpcClient.h"

#include <boost/asio.hpp>
#include <boost/asio/signal_set.hpp>
#include <cstdlib>
#include <iostream>

int main()
{
    try {
        auto& cfg = ConfigMgr::Inst();
        AsioIOServicePool::GetInstance();
        MysqlMgr::GetInstance();
        StatusGrpcClient::GetInstance();
        LogicSystem::GetInstance();

        boost::asio::io_context io_context;
        boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
        signals.async_wait([&io_context](auto, auto) {
            AsioIOServicePool::GetInstance()->Stop();
            io_context.stop();
        });

        auto port_str = cfg["SelfServer"]["Port"];
        if (port_str.empty()) {
            port_str = "8090";
        }
        short port = static_cast<short>(std::stoi(port_str));
        CServer server(io_context, port);
        io_context.run();
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
