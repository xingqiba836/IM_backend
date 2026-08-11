#include "StatusGrpcClient.h"

#include "ConfigMgr.h"
#include "const.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>

struct StatusGrpcClient::StatusConPool {
    StatusConPool(size_t poolSize, const std::string& host, const std::string& port)
        : poolSize_(poolSize), host_(host), port_(port), b_stop_(false)
    {
        for (size_t i = 0; i < poolSize_; ++i) {
            std::shared_ptr<grpc::Channel> channel = grpc::CreateChannel(
                host_ + ":" + port_, grpc::InsecureChannelCredentials());
            connections_.push(message::StatusService::NewStub(channel));
        }
    }

    ~StatusConPool()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Close();
        while (!connections_.empty()) {
            connections_.pop();
        }
    }

    std::unique_ptr<message::StatusService::Stub> getConnection()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] { return b_stop_ || !connections_.empty(); });
        if (b_stop_) {
            return nullptr;
        }
        auto stub = std::move(connections_.front());
        connections_.pop();
        return stub;
    }

    void returnConnection(std::unique_ptr<message::StatusService::Stub> stub)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (b_stop_ || !stub) {
            return;
        }
        connections_.push(std::move(stub));
        cond_.notify_one();
    }

    void Close()
    {
        b_stop_ = true;
        cond_.notify_all();
    }

private:
    std::atomic<bool> b_stop_;
    size_t poolSize_;
    std::string host_;
    std::string port_;
    std::queue<std::unique_ptr<message::StatusService::Stub>> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

StatusGrpcClient::~StatusGrpcClient() = default;

StatusGrpcClient::StatusGrpcClient()
{
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["StatusServer"]["Host"];
    if (host.empty()) {
        host = "127.0.0.1";
    }
    std::string port = cfg["StatusServer"]["Port"];
    if (port.empty()) {
        port = "50052";
    }
    pool_.reset(new StatusConPool(5, host, port));
}

message::GetChatServerRsp StatusGrpcClient::GetChatServer(int uid)
{
    grpc::ClientContext context;
    message::GetChatServerReq request;
    message::GetChatServerRsp reply;
    request.set_uid(uid);

    auto stub = pool_->getConnection();
    if (!stub) {
        reply.set_error(ErrorCodes::RPCFailed);
        return reply;
    }

    grpc::Status status = stub->GetChatServer(&context, request, &reply);
    pool_->returnConnection(std::move(stub));

    if (status.ok()) {
        return reply;
    }

    reply.set_error(ErrorCodes::RPCFailed);
    return reply;
}

message::LoginRsp StatusGrpcClient::Login(int uid, const std::string& token)
{
    grpc::ClientContext context;
    message::LoginReq request;
    message::LoginRsp reply;
    request.set_uid(uid);
    request.set_token(token);

    auto stub = pool_->getConnection();
    if (!stub) {
        reply.set_error(ErrorCodes::RPCFailed);
        return reply;
    }

    grpc::Status status = stub->Login(&context, request, &reply);
    pool_->returnConnection(std::move(stub));

    if (status.ok()) {
        return reply;
    }

    reply.set_error(ErrorCodes::RPCFailed);
    return reply;
}
