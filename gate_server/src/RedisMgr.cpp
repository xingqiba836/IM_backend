#include "RedisMgr.h"

#include "ConfigMgr.h"

#include <hiredis/hiredis.h>

#include <atomic>
#include <condition_variable>
#include <cstring>
#include <iostream>
#include <mutex>
#include <queue>
#include <stdexcept>

namespace {

void FreeReply(redisReply* reply)
{
    if (reply != nullptr) {
        freeReplyObject(reply);
    }
}

bool ReplyIsOk(redisReply* reply)
{
    return reply != nullptr && reply->type == REDIS_REPLY_STATUS &&
           (strcmp(reply->str, "OK") == 0 || strcmp(reply->str, "ok") == 0);
}

bool AuthContext(redisContext* context, const std::string& password)
{
    if (password.empty()) {
        return true;
    }
    redisReply* reply = static_cast<redisReply*>(redisCommand(context, "AUTH %s", password.c_str()));
    if (reply == nullptr || reply->type == REDIS_REPLY_ERROR) {
        std::cout << "Redis AUTH failed" << std::endl;
        FreeReply(reply);
        return false;
    }
    FreeReply(reply);
    std::cout << "Redis AUTH success" << std::endl;
    return true;
}

} // namespace

struct RedisMgr::RedisConPool {
    RedisConPool(size_t poolSize, const std::string& host, int port, const std::string& pwd)
        : poolSize_(poolSize), host_(host), port_(port), pwd_(pwd), b_stop_(false)
    {
        for (size_t i = 0; i < poolSize_; ++i) {
            redisContext* context = redisConnect(host_.c_str(), port_);
            if (context == nullptr || context->err != 0) {
                if (context != nullptr) {
                    std::cout << "redis connect error: " << context->errstr << std::endl;
                    redisFree(context);
                }
                continue;
            }
            if (!AuthContext(context, pwd_)) {
                redisFree(context);
                continue;
            }
            connections_.push(context);
        }
        if (connections_.empty()) {
            throw std::runtime_error("RedisConPool: no available connections");
        }
    }

    ~RedisConPool()
    {
        Close();
    }

    redisContext* getConnection()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        cond_.wait(lock, [this] { return b_stop_ || !connections_.empty(); });
        if (b_stop_) {
            return nullptr;
        }
        redisContext* context = connections_.front();
        connections_.pop();
        return context;
    }

    void returnConnection(redisContext* context)
    {
        if (context == nullptr) {
            return;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (b_stop_) {
            redisFree(context);
            return;
        }
        connections_.push(context);
        cond_.notify_one();
    }

    void Close()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        b_stop_ = true;
        while (!connections_.empty()) {
            redisFree(connections_.front());
            connections_.pop();
        }
        cond_.notify_all();
    }

    std::atomic<bool> b_stop_{false};
    size_t poolSize_;
    std::string host_;
    int port_;
    std::string pwd_;
    std::queue<redisContext*> connections_;
    std::mutex mutex_;
    std::condition_variable cond_;
};

RedisMgr::RedisMgr()
{
    auto& cfg = ConfigMgr::Inst();
    std::string host = cfg["Redis"]["Host"];
    if (host.empty()) {
        host = "127.0.0.1";
    }
    std::string port_str = cfg["Redis"]["Port"];
    int port = 6379;
    if (!port_str.empty()) {
        port = std::stoi(port_str);
    }
    std::string pwd = cfg["Redis"]["Passwd"];
    _con_pool.reset(new RedisConPool(5, host, port, pwd));
}

RedisMgr::~RedisMgr()
{
    Close();
}

void RedisMgr::Close()
{
    if (_con_pool) {
        _con_pool->Close();
    }
}

bool RedisMgr::Get(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(redisCommand(connect, "GET %s", key.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_STRING) {
        std::cout << "[ GET " << key << " ] failed" << std::endl;
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    value = reply->str;
    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::Set(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply =
        static_cast<redisReply*>(redisCommand(connect, "SET %s %s", key.c_str(), value.c_str()));
    if (!ReplyIsOk(reply)) {
        std::cout << "[ SET " << key << " ] failed" << std::endl;
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::SetEx(const std::string& key, const std::string& value, int expire_seconds)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(
        redisCommand(connect, "SET %s %s EX %d", key.c_str(), value.c_str(), expire_seconds));
    if (!ReplyIsOk(reply)) {
        std::cout << "[ SETEX " << key << " ] failed" << std::endl;
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::Auth(const std::string& password)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }
    bool ok = AuthContext(connect, password);
    _con_pool->returnConnection(connect);
    return ok;
}

bool RedisMgr::LPush(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply =
        static_cast<redisReply*>(redisCommand(connect, "LPUSH %s %s", key.c_str(), value.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::LPop(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(redisCommand(connect, "LPOP %s", key.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_STRING) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    value = reply->str;
    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::RPush(const std::string& key, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply =
        static_cast<redisReply*>(redisCommand(connect, "RPUSH %s %s", key.c_str(), value.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer <= 0) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::RPop(const std::string& key, std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(redisCommand(connect, "RPOP %s", key.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_STRING) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    value = reply->str;
    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::HSet(const std::string& key, const std::string& hkey, const std::string& value)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(
        redisCommand(connect, "HSET %s %s %s", key.c_str(), hkey.c_str(), value.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::HSet(const char* key, const char* hkey, const char* hvalue, size_t hvaluelen)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    const char* argv[4];
    size_t argvlen[4];
    argv[0] = "HSET";
    argvlen[0] = 4;
    argv[1] = key;
    argvlen[1] = strlen(key);
    argv[2] = hkey;
    argvlen[2] = strlen(hkey);
    argv[3] = hvalue;
    argvlen[3] = hvaluelen;

    redisReply* reply = static_cast<redisReply*>(redisCommandArgv(connect, 4, argv, argvlen));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

std::string RedisMgr::HGet(const std::string& key, const std::string& hkey)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return "";
    }

    const char* argv[3];
    size_t argvlen[3];
    argv[0] = "HGET";
    argvlen[0] = 4;
    argv[1] = key.c_str();
    argvlen[1] = key.length();
    argv[2] = hkey.c_str();
    argvlen[2] = hkey.length();

    redisReply* reply = static_cast<redisReply*>(redisCommandArgv(connect, 3, argv, argvlen));
    if (reply == nullptr || reply->type != REDIS_REPLY_STRING) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return "";
    }

    std::string value = reply->str;
    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return value;
}

bool RedisMgr::HDel(const std::string& key, const std::string& hkey)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply =
        static_cast<redisReply*>(redisCommand(connect, "HDEL %s %s", key.c_str(), hkey.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::Del(const std::string& key)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(redisCommand(connect, "DEL %s", key.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}

bool RedisMgr::ExistsKey(const std::string& key)
{
    redisContext* connect = _con_pool->getConnection();
    if (connect == nullptr) {
        return false;
    }

    redisReply* reply = static_cast<redisReply*>(redisCommand(connect, "EXISTS %s", key.c_str()));
    if (reply == nullptr || reply->type != REDIS_REPLY_INTEGER || reply->integer == 0) {
        FreeReply(reply);
        _con_pool->returnConnection(connect);
        return false;
    }

    FreeReply(reply);
    _con_pool->returnConnection(connect);
    return true;
}
