#pragma once

#include "CSession.h"
#include "Singleton.h"
#include "const.h"
#include "protocol.h"

#include <condition_variable>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>

class LogicNode;

class LogicSystem : public Singleton<LogicSystem> {
    friend class Singleton<LogicSystem>;

public:
    ~LogicSystem();

    void PostMsgToQue(std::shared_ptr<LogicNode> msg);

private:
    LogicSystem();

    using MsgHandler =
        std::function<void(std::shared_ptr<CSession>, const short&, const std::string&)>;

    void RegisterCallBacks();
    void DealMsg();
    void LoginHandler(std::shared_ptr<CSession> session, const short& msg_id,
                      const std::string& msg_data);

    std::thread _worker_thread;
    std::queue<std::shared_ptr<LogicNode>> _msg_que;
    std::mutex _mutex;
    std::condition_variable _consume;
    bool _b_stop = false;
    std::map<short, MsgHandler> _fun_callbacks;
    std::map<int, std::shared_ptr<UserInfo>> _users;
};
