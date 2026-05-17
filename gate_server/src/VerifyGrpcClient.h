#pragma once

#include "Singleton.h"
#include "message.grpc.pb.h"

#include <grpcpp/grpcpp.h>
#include <memory>
#include <string>

class VerifyGrpcClient : public Singleton<VerifyGrpcClient> {
    friend class Singleton<VerifyGrpcClient>;

public:
    message::GetVarifyRsp GetVarifyCode(const std::string& email);

private:
    VerifyGrpcClient();

    std::unique_ptr<message::VarifyService::Stub> stub_;
};
