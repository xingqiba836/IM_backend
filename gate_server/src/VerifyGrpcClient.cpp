#include "VerifyGrpcClient.h"

#include "ConfigMgr.h"
#include "const.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <queue>
#include <sstream>

struct VerifyGrpcClient::RPConPool {
public:
    RPConPool(size_t poolSize, const std::string& host, const std::string& port)
        : poolSize_(poolSize), host_(host), port_(port), b_stop_(false)
    {
        for (size_t i = 0; i < poolSize_; ++i) {
            std::shared_ptr<grpc::Channel> channel = grpc::CreateChannel(
                host_ + ":" + port_, grpc::InsecureChannelCredentials());
            connections_.push(message::VarifyService::NewStub(channel));
        }
    }

    ~RPConPool()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        Close();
        while (!connections_.empty()) {
            connections_.pop();
        }
    }

    std::unique_ptr<message::VarifyService::Stub> getConnection()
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

    void returnConnection(std::unique_ptr<message::VarifyService::Stub> stub)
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
    std::queue<std::unique_ptr<message::VarifyService::Stub>> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

VerifyGrpcClient::~VerifyGrpcClient() = default;

VerifyGrpcClient::VerifyGrpcClient()
{
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["VarifyServer"]["Host"];
    if (host.empty()) {
        host = "127.0.0.1";
    }
    std::string port = cfg["VarifyServer"]["Port"];
    if (port.empty()) {
        port = "50051";
    }
    pool_.reset(new RPConPool(5, host, port));
}

message::GetVarifyRsp VerifyGrpcClient::GetVarifyCode(const std::string& email)
{
    grpc::ClientContext context;
    message::GetVarifyReq request;
    message::GetVarifyRsp reply;
    request.set_email(email);

    auto stub = pool_->getConnection();
    if (!stub) {
        message::GetVarifyRsp failed;
        failed.set_error(ErrorCodes::RPCFailed);
        return failed;
    }

    grpc::Status status = stub->GetVarifyCode(&context, request, &reply);
    pool_->returnConnection(std::move(stub));

    if (status.ok()) {
        return reply;
    }

    message::GetVarifyRsp failed;
    failed.set_error(ErrorCodes::RPCFailed);
    return failed;
}
