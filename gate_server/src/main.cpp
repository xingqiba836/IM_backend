#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ConfigMgr.h"
#include "LogicSystem.h"
#include "MysqlMgr.h"
#include "RedisMgr.h"
#include "StatusGrpcClient.h"
#include "const.h"

#include <boost/asio/signal_set.hpp>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>

int main()
{
    try {
        std::string gate_port_str = ConfigMgr::Inst()["GateServer"]["Port"];
        if (gate_port_str.empty()) {
            gate_port_str = "8080";
        }
        unsigned short port = static_cast<unsigned short>(std::stoi(gate_port_str));

        AsioIOServicePool::GetInstance();
        try {
            RedisMgr::GetInstance();
        } catch (std::exception const& e) {
            std::cerr << "Redis init failed: " << e.what() << std::endl;
            return EXIT_FAILURE;
        }
        try {
            MysqlMgr::GetInstance();
        } catch (std::exception const& e) {
            std::cerr << "MySQL init failed: " << e.what() << std::endl;
            return EXIT_FAILURE;
        }
        try {
            StatusGrpcClient::GetInstance();
        } catch (std::exception const& e) {
            std::cerr << "StatusGrpcClient init failed: " << e.what() << std::endl;
            return EXIT_FAILURE;
        }

        net::io_context ioc{1};
        boost::asio::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc](const boost::system::error_code& error, int /*signal_number*/) {
            if (error) {
                return;
            }
            AsioIOServicePool::GetInstance()->Stop();
            ioc.stop();
        });

        LogicSystem::GetInstance();
        std::cout << "GateServer started on 0.0.0.0:" << port
                  << ", visit http://127.0.0.1:" << port << std::endl;
        std::make_shared<CServer>(ioc, port)->Start();
        ioc.run();
    } catch (std::exception const& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
