#pragma once

#include "Singleton.h"
#include "message.grpc.pb.h"

#include <grpcpp/grpcpp.h>
#include <memory>
#include <string>

class StatusGrpcClient : public Singleton<StatusGrpcClient> {
    friend class Singleton<StatusGrpcClient>;

public:
    ~StatusGrpcClient();
    message::GetChatServerRsp GetChatServer(int uid);

private:
    StatusGrpcClient();

    struct StatusConPool;
    std::unique_ptr<StatusConPool> pool_;
};
