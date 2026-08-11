#include "ChatServiceImpl.h"

#include "Defer.h"
#include "MysqlMgr.h"
#include "RedisMgr.h"
#include "UserMgr.h"
#include "CSession.h"
#include "error_codes.h"
#include "protocol.h"

#include <json/reader.h>
#include <json/value.h>

#include <iostream>

bool ChatServiceImpl::GetBaseInfo(const std::string& base_key, int uid,
                                  std::shared_ptr<UserInfo>& userinfo)
{
    std::string info_str;
    if (RedisMgr::GetInstance()->Get(base_key, info_str) && !info_str.empty()) {
        Json::Value root;
        Json::Reader reader;
        if (reader.parse(info_str, root)) {
            userinfo = std::make_shared<UserInfo>();
            userinfo->uid = root["uid"].asInt();
            userinfo->name = root["name"].asString();
            userinfo->pwd = root["pwd"].asString();
            userinfo->email = root["email"].asString();
            userinfo->nick = root["nick"].asString();
            userinfo->desc = root["desc"].asString();
            userinfo->sex = root["sex"].asInt();
            userinfo->icon = root["icon"].asString();
            return true;
        }
    }

    userinfo = MysqlMgr::GetInstance()->GetUser(uid);
    if (!userinfo) {
        return false;
    }

    Json::Value root;
    root["uid"] = userinfo->uid;
    root["name"] = userinfo->name;
    root["pwd"] = userinfo->pwd;
    root["email"] = userinfo->email;
    root["nick"] = userinfo->nick;
    root["desc"] = userinfo->desc;
    root["sex"] = userinfo->sex;
    root["icon"] = userinfo->icon;
    RedisMgr::GetInstance()->Set(base_key, root.toStyledString());
    return true;
}

grpc::Status ChatServiceImpl::NotifyAddFriend(grpc::ServerContext* /*context*/,
                                              const message::AddFriendReq* request,
                                              message::AddFriendRsp* reply)
{
    reply->set_error(ErrorCodes::Success);
    reply->set_applyuid(request->applyuid());
    reply->set_touid(request->touid());

    auto session = UserMgr::GetInstance()->GetSession(request->touid());
    if (!session) {
        return grpc::Status::OK;
    }

    Json::Value rtvalue;
    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["applyuid"] = request->applyuid();
    rtvalue["name"] = request->name();
    rtvalue["desc"] = request->desc();
    rtvalue["icon"] = request->icon();
    rtvalue["nick"] = request->nick();
    rtvalue["sex"] = request->sex();
    rtvalue["touid"] = request->touid();
    session->Send(rtvalue.toStyledString(), ID_NOTIFY_ADD_FRIEND_REQ);
    return grpc::Status::OK;
}

grpc::Status ChatServiceImpl::RplyAddFriend(grpc::ServerContext* /*context*/,
                                            const message::RplyFriendReq* request,
                                            message::RplyFriendRsp* reply)
{
    reply->set_error(ErrorCodes::Success);
    reply->set_rplyuid(request->rplyuid());
    reply->set_touid(request->touid());
    return grpc::Status::OK;
}

grpc::Status ChatServiceImpl::SendChatMsg(grpc::ServerContext* /*context*/,
                                          const message::SendChatMsgReq* request,
                                          message::SendChatMsgRsp* reply)
{
    reply->set_error(ErrorCodes::Success);
    reply->set_fromuid(request->fromuid());
    reply->set_touid(request->touid());
    return grpc::Status::OK;
}

grpc::Status ChatServiceImpl::NotifyAuthFriend(grpc::ServerContext* /*context*/,
                                               const message::AuthFriendReq* request,
                                               message::AuthFriendRsp* reply)
{
    reply->set_error(ErrorCodes::Success);
    reply->set_fromuid(request->fromuid());
    reply->set_touid(request->touid());

    auto session = UserMgr::GetInstance()->GetSession(request->touid());
    if (!session) {
        return grpc::Status::OK;
    }

    Json::Value rtvalue;
    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["fromuid"] = request->fromuid();
    rtvalue["touid"] = request->touid();

    auto user_info = std::make_shared<UserInfo>();
    if (GetBaseInfo(USER_BASE_INFO + std::to_string(request->fromuid()), request->fromuid(),
                    user_info)) {
        rtvalue["name"] = user_info->name;
        rtvalue["nick"] = user_info->nick;
        rtvalue["icon"] = user_info->icon;
        rtvalue["sex"] = user_info->sex;
    } else {
        rtvalue["error"] = ErrorCodes::UidInvalid;
    }

    session->Send(rtvalue.toStyledString(), ID_NOTIFY_AUTH_FRIEND_REQ);
    return grpc::Status::OK;
}

grpc::Status ChatServiceImpl::NotifyTextChatMsg(grpc::ServerContext* /*context*/,
                                                const message::TextChatMsgReq* request,
                                                message::TextChatMsgRsp* reply)
{
    reply->set_error(ErrorCodes::Success);
    reply->set_fromuid(request->fromuid());
    reply->set_touid(request->touid());

    auto session = UserMgr::GetInstance()->GetSession(request->touid());
    if (!session) {
        return grpc::Status::OK;
    }

    Json::Value rtvalue;
    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["fromuid"] = request->fromuid();
    rtvalue["touid"] = request->touid();
    Json::Value text_array;
    for (const auto& msg : request->textmsgs()) {
        Json::Value element;
        element["content"] = msg.msgcontent();
        element["msgid"] = msg.msgid();
        text_array.append(element);
        auto* out = reply->add_textmsgs();
        out->set_msgid(msg.msgid());
        out->set_msgcontent(msg.msgcontent());
    }
    rtvalue["text_array"] = text_array;
    session->Send(rtvalue.toStyledString(), ID_NOTIFY_TEXT_CHAT_MSG_REQ);
    return grpc::Status::OK;
}
