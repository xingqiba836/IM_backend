#pragma once

#include "Singleton.h"
#include "message.grpc.pb.h"

#include <grpcpp/grpcpp.h>
#include <memory>
#include <string>

class VerifyGrpcClient : public Singleton<VerifyGrpcClient> {
    friend class Singleton<VerifyGrpcClient>;

public:
    ~VerifyGrpcClient();
    message::GetVarifyRsp GetVarifyCode(const std::string& email);

private:
    VerifyGrpcClient();

    struct RPConPool;
    std::unique_ptr<RPConPool> pool_;
};
