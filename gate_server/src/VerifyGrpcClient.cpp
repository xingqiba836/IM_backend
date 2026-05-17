#include "VerifyGrpcClient.h"

#include "ConfigMgr.h"
#include "const.h"

#include <sstream>

VerifyGrpcClient::VerifyGrpcClient()
{
    std::string host = gCfgMgr["VarifyServer"]["Host"];
    if (host.empty()) {
        host = "127.0.0.1";
    }
    std::string port = gCfgMgr["VarifyServer"]["Port"];
    if (port.empty()) {
        port = "50051";
    }

    std::ostringstream addr;
    addr << host << ":" << port;
    auto channel = grpc::CreateChannel(addr.str(), grpc::InsecureChannelCredentials());
    stub_ = message::VarifyService::NewStub(channel);
}

message::GetVarifyRsp VerifyGrpcClient::GetVarifyCode(const std::string& email)
{
    grpc::ClientContext context;
    message::GetVarifyReq request;
    message::GetVarifyRsp reply;
    request.set_email(email);

    grpc::Status status = stub_->GetVarifyCode(&context, request, &reply);
    if (status.ok()) {
        return reply;
    }

    message::GetVarifyRsp failed;
    failed.set_error(ErrorCodes::RPCFailed);
    return failed;
}
