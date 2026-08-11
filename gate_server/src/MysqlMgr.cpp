#include "MysqlMgr.h"

MysqlMgr::~MysqlMgr() = default;

int MysqlMgr::RegUser(const std::string& name, const std::string& email, const std::string& pwd)
{
    return _dao.RegUser(name, email, pwd);
}

bool MysqlMgr::CheckEmail(const std::string& name, const std::string& email)
{
    return _dao.CheckEmail(name, email);
}

bool MysqlMgr::UpdatePwd(const std::string& name, const std::string& pwd)
{
    return _dao.UpdatePwd(name, pwd);
}

bool MysqlMgr::CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo)
{
    return _dao.CheckPwd(name, pwd, userInfo);
}

std::shared_ptr<UserInfo> MysqlMgr::GetUser(int uid)
{
    return _dao.GetUser(uid);
}

std::shared_ptr<UserInfo> MysqlMgr::GetUser(const std::string& name)
{
    return _dao.GetUser(name);
}

bool MysqlMgr::AddFriendApply(int from, int to)
{
    return _dao.AddFriendApply(from, to);
}

bool MysqlMgr::AuthFriendApply(int from, int to)
{
    return _dao.AuthFriendApply(from, to);
}

bool MysqlMgr::AddFriend(int self_id, int friend_id, const std::string& back)
{
    return _dao.AddFriend(self_id, friend_id, back);
}

bool MysqlMgr::GetApplyList(int to_uid, std::vector<std::shared_ptr<ApplyInfo>>& list)
{
    return _dao.GetApplyList(to_uid, list);
}

bool MysqlMgr::GetFriendList(int self_id, std::vector<std::shared_ptr<UserInfo>>& list)
{
    return _dao.GetFriendList(self_id, list);
}

MysqlMgr::MysqlMgr() = default;
