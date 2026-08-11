#include "LogicSystem.h"

#include "ChatGrpcClient.h"
#include "ConfigMgr.h"
#include "Defer.h"
#include "LogicNode.h"
#include "MysqlMgr.h"
#include "RedisMgr.h"
#include "UserMgr.h"
#include "error_codes.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <json/reader.h>
#include <json/value.h>
#include <utility>

LogicSystem::LogicSystem() : _b_stop(false)
{
    RegisterCallBacks();
    _worker_thread = std::thread(&LogicSystem::DealMsg, this);
}

LogicSystem::~LogicSystem()
{
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _b_stop = true;
    }
    _consume.notify_one();
    if (_worker_thread.joinable()) {
        _worker_thread.join();
    }
}

void LogicSystem::RegisterCallBacks()
{
    _fun_callbacks[MSG_CHAT_LOGIN] = std::bind(&LogicSystem::LoginHandler, this,
                                               std::placeholders::_1, std::placeholders::_2,
                                               std::placeholders::_3);
    _fun_callbacks[ID_SEARCH_USER_REQ] = std::bind(&LogicSystem::SearchInfo, this,
                                                   std::placeholders::_1, std::placeholders::_2,
                                                   std::placeholders::_3);
    _fun_callbacks[ID_ADD_FRIEND_REQ] = std::bind(&LogicSystem::AddFriendApply, this,
                                                  std::placeholders::_1, std::placeholders::_2,
                                                  std::placeholders::_3);
    _fun_callbacks[ID_AUTH_FRIEND_REQ] = std::bind(&LogicSystem::AuthFriendApply, this,
                                                   std::placeholders::_1, std::placeholders::_2,
                                                   std::placeholders::_3);
    _fun_callbacks[ID_TEXT_CHAT_MSG_REQ] = std::bind(&LogicSystem::DealChatTextMsg, this,
                                                     std::placeholders::_1, std::placeholders::_2,
                                                     std::placeholders::_3);
    _fun_callbacks[ID_HEART_BEAT_REQ] = std::bind(&LogicSystem::HeartBeatHandler, this,
                                                  std::placeholders::_1, std::placeholders::_2,
                                                  std::placeholders::_3);
}

void LogicSystem::PostMsgToQue(std::shared_ptr<LogicNode> msg)
{
    std::lock_guard<std::mutex> lock(_mutex);
    _msg_que.push(std::move(msg));
    _consume.notify_one();
}

void LogicSystem::DealMsg()
{
    while (true) {
        std::shared_ptr<LogicNode> msg_node;
        {
            std::unique_lock<std::mutex> lock(_mutex);
            _consume.wait(lock, [this]() { return !_msg_que.empty() || _b_stop; });
            if (_b_stop) {
                break;
            }
            msg_node = _msg_que.front();
            _msg_que.pop();
        }

        auto session = msg_node->_session;
        auto recvnode = msg_node->_recvnode;
        auto msg_id = recvnode->_msg_id;
        std::string msg_data(recvnode->_data, recvnode->_total_len);

        auto it = _fun_callbacks.find(msg_id);
        if (it != _fun_callbacks.end()) {
            it->second(session, msg_id, msg_data);
        } else {
            std::cout << "no handler for msg_id " << msg_id << std::endl;
        }
    }
}

bool LogicSystem::GetBaseInfo(const std::string& base_key, int uid,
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

bool LogicSystem::GetFriendApplyInfo(int uid, std::vector<std::shared_ptr<ApplyInfo>>& list)
{
    return MysqlMgr::GetInstance()->GetApplyList(uid, list);
}

bool LogicSystem::GetFriendList(int uid, std::vector<std::shared_ptr<UserInfo>>& list)
{
    return MysqlMgr::GetInstance()->GetFriendList(uid, list);
}

void LogicSystem::LoginHandler(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                               const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);
    auto uid = root["uid"].asInt();
    auto token = root["token"].asString();
    std::cout << "user login uid is " << uid << " user token is " << token << std::endl;

    Json::Value rtvalue;
    Defer defer([&rtvalue, session]() {
        session->Send(rtvalue.toStyledString(), MSG_CHAT_LOGIN_RSP);
    });

    std::string uid_str = std::to_string(uid);
    std::string token_value;
    if (!RedisMgr::GetInstance()->Get(USERTOKENPREFIX + uid_str, token_value)) {
        rtvalue["error"] = ErrorCodes::UidInvalid;
        return;
    }
    if (token_value != token) {
        rtvalue["error"] = ErrorCodes::TokenInvalid;
        return;
    }

    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["token"] = token;

    auto user_info = std::make_shared<UserInfo>();
    if (!GetBaseInfo(USER_BASE_INFO + uid_str, uid, user_info)) {
        rtvalue["error"] = ErrorCodes::UidInvalid;
        return;
    }

    rtvalue["uid"] = uid;
    rtvalue["pwd"] = user_info->pwd;
    rtvalue["name"] = user_info->name;
    rtvalue["email"] = user_info->email;
    rtvalue["nick"] = user_info->nick;
    rtvalue["desc"] = user_info->desc;
    rtvalue["sex"] = user_info->sex;
    rtvalue["icon"] = user_info->icon;

    std::vector<std::shared_ptr<ApplyInfo>> apply_list;
    if (GetFriendApplyInfo(uid, apply_list)) {
        for (auto& apply : apply_list) {
            Json::Value obj;
            obj["name"] = apply->_name;
            obj["uid"] = apply->_uid;
            obj["icon"] = apply->_icon;
            obj["nick"] = apply->_nick;
            obj["sex"] = apply->_sex;
            obj["desc"] = apply->_desc;
            obj["status"] = apply->_status;
            rtvalue["apply_list"].append(obj);
        }
    }

    std::vector<std::shared_ptr<UserInfo>> friend_list;
    GetFriendList(uid, friend_list);
    for (auto& friend_ele : friend_list) {
        Json::Value obj;
        obj["name"] = friend_ele->name;
        obj["uid"] = friend_ele->uid;
        obj["icon"] = friend_ele->icon;
        obj["nick"] = friend_ele->nick;
        obj["sex"] = friend_ele->sex;
        obj["desc"] = friend_ele->desc;
        obj["back"] = friend_ele->back;
        rtvalue["friend_list"].append(obj);
    }

    // LOGIN_COUNT is refreshed by CServer heartbeat timer (avoids lock churn on every login).
    auto server_name = ConfigMgr::Inst()["SelfServer"]["Name"];
    session->SetUserId(uid);
    session->UpdateHeartbeat();
    RedisMgr::GetInstance()->Set(USERIPPREFIX + uid_str, server_name);
    UserMgr::GetInstance()->SetUserSession(uid, session);
}

void LogicSystem::SearchInfo(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                             const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);

    Json::Value rtvalue;
    Defer defer([&rtvalue, session]() {
        session->Send(rtvalue.toStyledString(), ID_SEARCH_USER_RSP);
    });

    auto uid_str = root["uid"].asString();
    std::shared_ptr<UserInfo> user_info;
    bool is_digit = !uid_str.empty() &&
                    std::all_of(uid_str.begin(), uid_str.end(),
                                [](unsigned char c) { return std::isdigit(c); });
    if (is_digit) {
        user_info = MysqlMgr::GetInstance()->GetUser(std::stoi(uid_str));
    } else {
        user_info = MysqlMgr::GetInstance()->GetUser(uid_str);
    }

    if (!user_info) {
        rtvalue["error"] = ErrorCodes::UidInvalid;
        return;
    }

    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["uid"] = user_info->uid;
    rtvalue["name"] = user_info->name;
    rtvalue["nick"] = user_info->nick;
    rtvalue["desc"] = user_info->desc;
    rtvalue["sex"] = user_info->sex;
    rtvalue["icon"] = user_info->icon;
}

void LogicSystem::AddFriendApply(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                                 const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);
    auto uid = root["uid"].asInt();
    auto touid = root["touid"].asInt();
    auto applyname = root["name"].asString();
    auto applydesc = root.isMember("desc") ? root["desc"].asString() : "";

    Json::Value rtvalue;
    Defer defer([&rtvalue, session]() {
        session->Send(rtvalue.toStyledString(), ID_ADD_FRIEND_RSP);
    });

    rtvalue["error"] = ErrorCodes::Success;
    MysqlMgr::GetInstance()->AddFriendApply(uid, touid);

    auto to_ip_key = USERIPPREFIX + std::to_string(touid);
    std::string to_ip_value;
    bool b_ip = RedisMgr::GetInstance()->Get(to_ip_key, to_ip_value);
    if (!b_ip) {
        return;
    }

    auto self_name = ConfigMgr::Inst()["SelfServer"]["Name"];
    auto apply_info = std::make_shared<UserInfo>();
    GetBaseInfo(USER_BASE_INFO + std::to_string(uid), uid, apply_info);

    if (to_ip_value == self_name) {
        auto peer = UserMgr::GetInstance()->GetSession(touid);
        if (peer) {
            Json::Value notify;
            notify["error"] = ErrorCodes::Success;
            notify["applyuid"] = uid;
            notify["name"] = applyname.empty() && apply_info ? apply_info->name : applyname;
            notify["desc"] = applydesc;
            notify["icon"] = apply_info ? apply_info->icon : "";
            notify["nick"] = apply_info ? apply_info->nick : "";
            notify["sex"] = apply_info ? apply_info->sex : 0;
            notify["touid"] = touid;
            peer->Send(notify.toStyledString(), ID_NOTIFY_ADD_FRIEND_REQ);
        }
        return;
    }

    message::AddFriendReq add_req;
    add_req.set_applyuid(uid);
    add_req.set_touid(touid);
    add_req.set_name(applyname.empty() && apply_info ? apply_info->name : applyname);
    add_req.set_desc(applydesc);
    if (apply_info) {
        add_req.set_icon(apply_info->icon);
        add_req.set_nick(apply_info->nick);
        add_req.set_sex(apply_info->sex);
    }
    ChatGrpcClient::GetInstance()->NotifyAddFriend(to_ip_value, add_req);
}

void LogicSystem::AuthFriendApply(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                                  const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);
    auto uid = root["fromuid"].asInt();
    auto touid = root["touid"].asInt();
    auto back_name = root.isMember("back") ? root["back"].asString() : "";

    Json::Value rtvalue;
    Defer defer([&rtvalue, session]() {
        session->Send(rtvalue.toStyledString(), ID_AUTH_FRIEND_RSP);
    });

    rtvalue["error"] = ErrorCodes::Success;
    MysqlMgr::GetInstance()->AuthFriendApply(uid, touid);
    MysqlMgr::GetInstance()->AddFriend(uid, touid, back_name);

    auto peer_info = std::make_shared<UserInfo>();
    if (GetBaseInfo(USER_BASE_INFO + std::to_string(touid), touid, peer_info)) {
        rtvalue["name"] = peer_info->name;
        rtvalue["nick"] = peer_info->nick;
        rtvalue["icon"] = peer_info->icon;
        rtvalue["sex"] = peer_info->sex;
        rtvalue["uid"] = touid;
    }

    auto to_ip_key = USERIPPREFIX + std::to_string(touid);
    std::string to_ip_value;
    bool b_ip = RedisMgr::GetInstance()->Get(to_ip_key, to_ip_value);
    if (!b_ip) {
        return;
    }

    auto self_name = ConfigMgr::Inst()["SelfServer"]["Name"];
    if (to_ip_value == self_name) {
        auto peer = UserMgr::GetInstance()->GetSession(touid);
        if (peer) {
            Json::Value notify;
            notify["error"] = ErrorCodes::Success;
            notify["fromuid"] = uid;
            notify["touid"] = touid;
            auto self_info = std::make_shared<UserInfo>();
            if (GetBaseInfo(USER_BASE_INFO + std::to_string(uid), uid, self_info)) {
                notify["name"] = self_info->name;
                notify["nick"] = self_info->nick;
                notify["icon"] = self_info->icon;
                notify["sex"] = self_info->sex;
            }
            peer->Send(notify.toStyledString(), ID_NOTIFY_AUTH_FRIEND_REQ);
        }
        return;
    }

    message::AuthFriendReq auth_req;
    auth_req.set_fromuid(uid);
    auth_req.set_touid(touid);
    ChatGrpcClient::GetInstance()->NotifyAuthFriend(to_ip_value, auth_req);
}

void LogicSystem::DealChatTextMsg(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                                  const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);

    auto uid = root["fromuid"].asInt();
    auto touid = root["touid"].asInt();
    const Json::Value arrays = root["text_array"];

    Json::Value rtvalue;
    rtvalue["error"] = ErrorCodes::Success;
    rtvalue["text_array"] = arrays;
    rtvalue["fromuid"] = uid;
    rtvalue["touid"] = touid;

    Defer defer([&rtvalue, session]() {
        session->Send(rtvalue.toStyledString(), ID_TEXT_CHAT_MSG_RSP);
    });

    auto to_ip_key = USERIPPREFIX + std::to_string(touid);
    std::string to_ip_value;
    if (!RedisMgr::GetInstance()->Get(to_ip_key, to_ip_value)) {
        return;
    }

    auto self_name = ConfigMgr::Inst()["SelfServer"]["Name"];
    if (to_ip_value == self_name) {
        auto peer = UserMgr::GetInstance()->GetSession(touid);
        if (peer) {
            peer->Send(rtvalue.toStyledString(), ID_NOTIFY_TEXT_CHAT_MSG_REQ);
        }
        return;
    }

    message::TextChatMsgReq text_msg_req;
    text_msg_req.set_fromuid(uid);
    text_msg_req.set_touid(touid);
    for (const auto& txt_obj : arrays) {
        auto* text_msg = text_msg_req.add_textmsgs();
        text_msg->set_msgid(txt_obj["msgid"].asString());
        text_msg->set_msgcontent(txt_obj["content"].asString());
    }
    ChatGrpcClient::GetInstance()->NotifyTextChatMsg(to_ip_value, text_msg_req);
}

void LogicSystem::HeartBeatHandler(std::shared_ptr<CSession> session, const short& /*msg_id*/,
                                   const std::string& msg_data)
{
    Json::Reader reader;
    Json::Value root;
    reader.parse(msg_data, root);
    auto uid = root["fromuid"].asInt();
    std::cout << "receive heart beat msg, uid is " << uid << std::endl;

    Json::Value rtvalue;
    rtvalue["error"] = ErrorCodes::Success;
    session->UpdateHeartbeat();
    session->Send(rtvalue.toStyledString(), ID_HEARTBEAT_RSP);
}
