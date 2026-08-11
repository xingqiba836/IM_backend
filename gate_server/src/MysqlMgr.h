#pragma once

#include "MysqlDao.h"
#include "Singleton.h"

#include <memory>
#include <string>
#include <vector>

class MysqlMgr : public Singleton<MysqlMgr> {
    friend class Singleton<MysqlMgr>;

public:
    ~MysqlMgr();
    int RegUser(const std::string& name, const std::string& email, const std::string& pwd);
    bool CheckEmail(const std::string& name, const std::string& email);
    bool UpdatePwd(const std::string& name, const std::string& pwd);
    bool CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo);
    std::shared_ptr<UserInfo> GetUser(int uid);
    std::shared_ptr<UserInfo> GetUser(const std::string& name);
    bool AddFriendApply(int from, int to);
    bool AuthFriendApply(int from, int to);
    bool AddFriend(int self_id, int friend_id, const std::string& back);
    bool GetApplyList(int to_uid, std::vector<std::shared_ptr<ApplyInfo>>& list);
    bool GetFriendList(int self_id, std::vector<std::shared_ptr<UserInfo>>& list);

private:
    MysqlMgr();

    MysqlDao _dao;
};
