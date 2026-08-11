#include "ChatGrpcClient.h"

#include "ConfigMgr.h"
#include "Defer.h"
#include "error_codes.h"

#include <atomic>
#include <condition_variable>
#include <grpcpp/grpcpp.h>
#include <iostream>
#include <mutex>
#include <queue>
#include <sstream>

struct ChatGrpcClient::ChatConPool {
    ChatConPool(size_t poolSize, const std::string& host, const std::string& port)
        : poolSize_(poolSize), host_(host), port_(port), b_stop_(false)
    {
        for (size_t i = 0; i < poolSize_; ++i) {
            auto channel = grpc::CreateChannel(host_ + ":" + port_, grpc::InsecureChannelCredentials());
            connections_.push(message::ChatService::NewStub(channel));
        }
    }

    ~ChatConPool()
    {
        Close();
        while (!connections_.empty()) {
            connections_.pop();
        }
    }

    std::unique_ptr<message::ChatService::Stub> getConnection()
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

    void returnConnection(std::unique_ptr<message::ChatService::Stub> stub)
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

    std::atomic<bool> b_stop_;
    size_t poolSize_;
    std::string host_;
    std::string port_;
    std::queue<std::unique_ptr<message::ChatService::Stub>> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

ChatGrpcClient::~ChatGrpcClient() = default;

ChatGrpcClient::ChatGrpcClient()
{
    auto& cfg = ConfigMgr::Inst();
    auto server_list = cfg["PeerServer"]["Servers"];
    std::stringstream ss(server_list);
    std::string word;
    while (std::getline(ss, word, ',')) {
        if (word.empty() || cfg[word]["Name"].empty()) {
            continue;
        }
        _pools[cfg[word]["Name"]] =
            std::make_unique<ChatConPool>(5, cfg[word]["Host"], cfg[word]["Port"]);
    }
}

message::AddFriendRsp ChatGrpcClient::NotifyAddFriend(const std::string& server_name,
                                                      const message::AddFriendReq& req)
{
    message::AddFriendRsp rsp;
    rsp.set_error(ErrorCodes::Success);
    auto find_iter = _pools.find(server_name);
    if (find_iter == _pools.end()) {
        return rsp;
    }
    grpc::ClientContext context;
    auto stub = find_iter->second->getConnection();
    if (!stub) {
        rsp.set_error(ErrorCodes::RPCFailed);
        return rsp;
    }
    Defer defer([&]() { find_iter->second->returnConnection(std::move(stub)); });
    auto status = stub->NotifyAddFriend(&context, req, &rsp);
    if (!status.ok()) {
        rsp.set_error(ErrorCodes::RPCFailed);
    }
    return rsp;
}

message::AuthFriendRsp ChatGrpcClient::NotifyAuthFriend(const std::string& server_name,
                                                        const message::AuthFriendReq& req)
{
    message::AuthFriendRsp rsp;
    rsp.set_error(ErrorCodes::Success);
    auto find_iter = _pools.find(server_name);
    if (find_iter == _pools.end()) {
        return rsp;
    }
    grpc::ClientContext context;
    auto stub = find_iter->second->getConnection();
    if (!stub) {
        rsp.set_error(ErrorCodes::RPCFailed);
        return rsp;
    }
    Defer defer([&]() { find_iter->second->returnConnection(std::move(stub)); });
    auto status = stub->NotifyAuthFriend(&context, req, &rsp);
    if (!status.ok()) {
        rsp.set_error(ErrorCodes::RPCFailed);
    }
    return rsp;
}

message::TextChatMsgRsp ChatGrpcClient::NotifyTextChatMsg(const std::string& server_name,
                                                          const message::TextChatMsgReq& req)
{
    message::TextChatMsgRsp rsp;
    rsp.set_error(ErrorCodes::Success);
    auto find_iter = _pools.find(server_name);
    if (find_iter == _pools.end()) {
        return rsp;
    }
    grpc::ClientContext context;
    auto stub = find_iter->second->getConnection();
    if (!stub) {
        rsp.set_error(ErrorCodes::RPCFailed);
        return rsp;
    }
    Defer defer([&]() { find_iter->second->returnConnection(std::move(stub)); });
    auto status = stub->NotifyTextChatMsg(&context, req, &rsp);
    if (!status.ok()) {
        rsp.set_error(ErrorCodes::RPCFailed);
    }
    return rsp;
}
