#pragma once

#include "Singleton.h"
#include "message.grpc.pb.h"

#include <memory>
#include <string>
#include <unordered_map>

class ChatGrpcClient : public Singleton<ChatGrpcClient> {
    friend class Singleton<ChatGrpcClient>;

public:
    ~ChatGrpcClient();

    message::AddFriendRsp NotifyAddFriend(const std::string& server_name,
                                          const message::AddFriendReq& req);
    message::AuthFriendRsp NotifyAuthFriend(const std::string& server_name,
                                            const message::AuthFriendReq& req);
    message::TextChatMsgRsp NotifyTextChatMsg(const std::string& server_name,
                                              const message::TextChatMsgReq& req);

private:
    ChatGrpcClient();

    struct ChatConPool;
    std::unordered_map<std::string, std::unique_ptr<ChatConPool>> _pools;
};
