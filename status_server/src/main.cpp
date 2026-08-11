#include "ConfigMgr.h"
#include "RedisMgr.h"
#include "StatusServiceImpl.h"

#include <boost/asio.hpp>
#include <boost/asio/signal_set.hpp>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

namespace {

void RunServer()
{
    RedisMgr::GetInstance();

    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["StatusServer"]["Host"];
    if (host.empty()) {
        host = "0.0.0.0";
    }
    std::string port = cfg["StatusServer"]["Port"];
    if (port.empty()) {
        port = "50052";
    }
    std::string server_address = host + ":" + port;

    StatusServiceImpl service;
    grpc::ServerBuilder builder;
    builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    std::cout << "StatusServer listening on " << server_address << std::endl;

    boost::asio::io_context io_context;
    boost::asio::signal_set signals(io_context, SIGINT, SIGTERM);
    signals.async_wait([&server](const boost::system::error_code& error, int /*signal_number*/) {
        if (!error) {
            std::cout << "Shutting down StatusServer..." << std::endl;
            server->Shutdown();
        }
    });

    std::thread([&io_context]() { io_context.run(); }).detach();
    server->Wait();
    io_context.stop();
}

} // namespace

int main()
{
    try {
        RunServer();
    } catch (std::exception const& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
