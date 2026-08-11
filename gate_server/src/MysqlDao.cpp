#include "MysqlDao.h"

#include "ConfigMgr.h"

#include <iostream>

namespace {

void FillUserInfo(sql::ResultSet& res, UserInfo& userInfo)
{
    userInfo.uid = res.getInt("uid");
    userInfo.name = res.getString("name");
    userInfo.email = res.getString("email");
    userInfo.pwd = res.getString("pwd");
    try {
        userInfo.nick = res.getString("nick");
        userInfo.desc = res.getString("desc");
        userInfo.sex = res.getInt("sex");
        userInfo.icon = res.getString("icon");
    } catch (...) {
        userInfo.nick = userInfo.name;
        userInfo.desc = "";
        userInfo.sex = 0;
        userInfo.icon = ":/res/head_1.jpg";
    }
    if (userInfo.nick.empty()) {
        userInfo.nick = userInfo.name;
    }
    if (userInfo.icon.empty()) {
        userInfo.icon = ":/res/head_1.jpg";
    }
}

} // namespace

MysqlDao::MysqlDao()
{
    auto& cfg = ConfigMgr::Inst();
    const auto& host = cfg["Mysql"]["Host"];
    const auto& port = cfg["Mysql"]["Port"];
    const auto& pwd = cfg["Mysql"]["Passwd"];
    const auto& schema = cfg["Mysql"]["Schema"];
    const auto& user = cfg["Mysql"]["User"];
    std::string url = "tcp://" + host + ":" + port;
    pool_.reset(new MySqlPool(url, user, pwd, schema, 5));
}

MysqlDao::~MysqlDao()
{
    if (pool_) {
        pool_->Close();
    }
}

int MysqlDao::RegUser(const std::string& name, const std::string& email, const std::string& pwd)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return -1;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> stmt(
            con->prepareStatement("CALL reg_user(?,?,?,@result)"));
        stmt->setString(1, name);
        stmt->setString(2, email);
        stmt->setString(3, pwd);
        stmt->execute();

        std::unique_ptr<sql::Statement> stmtResult(con->createStatement());
        std::unique_ptr<sql::ResultSet> res(stmtResult->executeQuery("SELECT @result AS result"));
        if (res->next()) {
            int result = res->getInt("result");
            std::cout << "reg_user result: " << result << std::endl;
            pool_->returnConnection(std::move(con));
            return result;
        }
        pool_->returnConnection(std::move(con));
        return -1;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        return -1;
    }
}

bool MysqlDao::CheckEmail(const std::string& name, const std::string& email)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT email FROM user WHERE name = ?"));
        pstmt->setString(1, name);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        while (res->next()) {
            std::cout << "Check Email: " << res->getString("email") << std::endl;
            if (email != res->getString("email")) {
                pool_->returnConnection(std::move(con));
                return false;
            }
            pool_->returnConnection(std::move(con));
            return true;
        }
        pool_->returnConnection(std::move(con));
        return false;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::UpdatePwd(const std::string& name, const std::string& newpwd)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("UPDATE user SET pwd = ? WHERE name = ?"));
        pstmt->setString(1, newpwd);
        pstmt->setString(2, name);
        int updateCount = pstmt->executeUpdate();
        pool_->returnConnection(std::move(con));
        return updateCount > 0;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::CheckPwd(const std::string& name, const std::string& pwd, UserInfo& userInfo)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT * FROM user WHERE name = ?"));
        pstmt->setString(1, name);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (!res->next()) {
            pool_->returnConnection(std::move(con));
            return false;
        }

        std::string origin_pwd = res->getString("pwd");
        if (pwd != origin_pwd) {
            pool_->returnConnection(std::move(con));
            return false;
        }

        FillUserInfo(*res, userInfo);
        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

std::shared_ptr<UserInfo> MysqlDao::GetUser(int uid)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return nullptr;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT * FROM user WHERE uid = ?"));
        pstmt->setInt(1, uid);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (!res->next()) {
            pool_->returnConnection(std::move(con));
            return nullptr;
        }

        auto user_info = std::make_shared<UserInfo>();
        FillUserInfo(*res, *user_info);
        pool_->returnConnection(std::move(con));
        return user_info;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return nullptr;
    }
}

std::shared_ptr<UserInfo> MysqlDao::GetUser(const std::string& name)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return nullptr;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(
            con->prepareStatement("SELECT * FROM user WHERE name = ?"));
        pstmt->setString(1, name);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        if (!res->next()) {
            pool_->returnConnection(std::move(con));
            return nullptr;
        }

        auto user_info = std::make_shared<UserInfo>();
        FillUserInfo(*res, *user_info);
        pool_->returnConnection(std::move(con));
        return user_info;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return nullptr;
    }
}

bool MysqlDao::AddFriendApply(int from, int to)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT INTO friend_apply (from_uid, to_uid) VALUES (?,?) "
            "ON DUPLICATE KEY UPDATE from_uid = from_uid, to_uid = to_uid"));
        pstmt->setInt(1, from);
        pstmt->setInt(2, to);
        pstmt->execute();
        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::AuthFriendApply(int from, int to)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        // from is applyer, to is accepter; update apply where from_uid=to (applicant was peer)
        // Course: AuthFriendApply(uid, touid) where uid authenticates touid's apply
        // so apply is from touid -> uid, status set to 1
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "UPDATE friend_apply SET status = 1 WHERE from_uid = ? AND to_uid = ?"));
        pstmt->setInt(1, to);
        pstmt->setInt(2, from);
        pstmt->executeUpdate();
        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::AddFriend(int self_id, int friend_id, const std::string& back)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "INSERT IGNORE INTO friend (self_id, friend_id, back) VALUES (?,?,?)"));
        pstmt->setInt(1, self_id);
        pstmt->setInt(2, friend_id);
        pstmt->setString(3, back);
        pstmt->execute();

        std::unique_ptr<sql::PreparedStatement> pstmt2(con->prepareStatement(
            "INSERT IGNORE INTO friend (self_id, friend_id, back) VALUES (?,?,?)"));
        pstmt2->setInt(1, friend_id);
        pstmt2->setInt(2, self_id);
        pstmt2->setString(3, "");
        pstmt2->execute();

        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::GetApplyList(int to_uid, std::vector<std::shared_ptr<ApplyInfo>>& list)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT apply.from_uid, apply.status, user.name, user.nick, user.sex, user.icon, "
            "user.`desc` FROM friend_apply AS apply JOIN user ON apply.from_uid = user.uid "
            "WHERE apply.to_uid = ?"));
        pstmt->setInt(1, to_uid);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        while (res->next()) {
            auto apply_ptr = std::make_shared<ApplyInfo>(
                res->getInt("from_uid"), res->getString("name"), res->getString("desc"),
                res->getString("icon"), res->getString("nick"), res->getInt("sex"),
                res->getInt("status"));
            list.push_back(apply_ptr);
        }
        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}

bool MysqlDao::GetFriendList(int self_id, std::vector<std::shared_ptr<UserInfo>>& list)
{
    auto con = pool_->getConnection();
    if (con == nullptr) {
        return false;
    }
    try {
        std::unique_ptr<sql::PreparedStatement> pstmt(con->prepareStatement(
            "SELECT u.*, f.back FROM friend AS f JOIN user AS u ON f.friend_id = u.uid "
            "WHERE f.self_id = ?"));
        pstmt->setInt(1, self_id);
        std::unique_ptr<sql::ResultSet> res(pstmt->executeQuery());
        while (res->next()) {
            auto info = std::make_shared<UserInfo>();
            FillUserInfo(*res, *info);
            try {
                info->back = res->getString("back");
            } catch (...) {
                info->back = "";
            }
            list.push_back(info);
        }
        pool_->returnConnection(std::move(con));
        return true;
    } catch (sql::SQLException& e) {
        pool_->returnConnection(std::move(con));
        std::cerr << "SQLException: " << e.what() << std::endl;
        return false;
    }
}
