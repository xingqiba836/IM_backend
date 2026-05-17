#include "ConfigMgr.h"
#include "error_codes.h"
#include "message.grpc.pb.h"

extern ConfigMgr gCfgMgr;

#include <grpcpp/grpcpp.h>
#include <iostream>
#include <memory>
#include <string>

namespace {

class VarifyServiceImpl final : public message::VarifyService::Service {
public:
    grpc::Status GetVarifyCode(grpc::ServerContext* /*context*/,
        const message::GetVarifyReq* request,
        message::GetVarifyRsp* reply) override
    {
        reply->set_error(ErrorCodes::Success);
        reply->set_email(request->email());
        reply->set_code("123456");
        std::cout << "VarifyServer generated code for " << request->email() << std::endl;
        return grpc::Status::OK;
    }
};

} // namespace

int main()
{
    std::string host = gCfgMgr["VarifyServer"]["Host"];
    if (host.empty()) {
        host = "127.0.0.1";
    }
    std::string port_str = gCfgMgr["VarifyServer"]["Port"];
    if (port_str.empty()) {
        port_str = "50051";
    }

    std::string addr = host + ":" + port_str;
    VarifyServiceImpl service;
    grpc::ServerBuilder builder;
    builder.AddListeningPort(addr, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
    std::cout << "VarifyServer listening on " << addr << std::endl;
    server->Wait();
    return 0;
}
