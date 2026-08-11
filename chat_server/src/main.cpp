#include "AsioIOServicePool.h"
#include "CServer.h"
#include "ChatGrpcClient.h"
#include "ChatServiceImpl.h"
#include "ConfigMgr.h"
#include "LogicSystem.h"
#include "MysqlMgr.h"
#include "RedisMgr.h"
#include "const.h"

#include <boost/asio.hpp>
#include <boost/asio/signal_set.hpp>
#include <cstdlib>
#include <grpcpp/grpcpp.h>
#include <iostream>
#include <memory>
#include <thread>

int main()
{
    auto& cfg = ConfigMgr::Inst();
    auto server_name = cfg["SelfServer"]["Name"];
    if (server_name.empty()) {
        server_name = "chatserver1";
    }

    try {
        AsioIOServicePool::GetInstance();
        RedisMgr::GetInstance()->HSet(LOGIN_COUNT, server_name, "0");
        MysqlMgr::GetInstance();
        ChatGrpcClient::GetInstance();
        LogicSystem::GetInstance();

        std::string rpc_host = cfg["SelfServer"]["Host"];
        if (rpc_host.empty()) {
            rpc_host = "0.0.0.0";
        }
        std::string rpc_port = cfg["SelfServer"]["RPCPort"];
        if (rpc_port.empty()) {
            rpc_port = "50055";
        }
        std::string server_address = rpc_host + ":" + rpc_port;

        ChatServiceImpl service;
        grpc::ServerBuilder builder;
        builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
        builder.RegisterService(&service);
        std::unique_ptr<grpc::Server> grpc_server(builder.BuildAndStart());
        std::cout << "RPC Server listening on " << server_address << std::endl;

        std::thread grpc_thread([&grpc_server]() { grpc_server->Wait(); });

        boost::asio::io_context io_context;
        boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
        signals.async_wait([&io_context, &grpc_server](auto, auto) {
            AsioIOServicePool::GetInstance()->Stop();
            io_context.stop();
            grpc_server->Shutdown();
        });

        auto port_str = cfg["SelfServer"]["Port"];
        if (port_str.empty()) {
            port_str = "8090";
        }
        short port = static_cast<short>(std::stoi(port_str));
        CServer server(io_context, port);
        io_context.run();

        RedisMgr::GetInstance()->HDel(LOGIN_COUNT, server_name);
        RedisMgr::GetInstance()->Close();
        grpc_thread.join();
    } catch (std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
