#pragma once

#include "MsgNode.h"
#include "protocol.h"

#include <boost/asio.hpp>
#include <ctime>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

class CServer;

class CSession : public std::enable_shared_from_this<CSession> {
public:
    CSession(boost::asio::io_context& io_context, CServer* server);
    ~CSession();

    tcp::socket& GetSocket();
    const std::string& GetUuid() const { return _uuid; }
    void SetUserId(int uid) { _user_uid = uid; }
    int GetUserId() const { return _user_uid; }

    void Start();
    void Send(const std::string& msg, short msgid);
    void Close();

    void UpdateHeartbeat();
    bool IsHeartbeatExpired(std::time_t now);
    void DealExceptionSession();

private:
    void AsyncReadHead(int total_len);
    void AsyncReadBody(int total_len);
    void asyncReadFull(std::size_t max_length,
                       std::function<void(const boost::system::error_code&, std::size_t)> handler);
    void asyncReadLen(std::size_t read_len, std::size_t total_len,
                      std::function<void(const boost::system::error_code&, std::size_t)> handler);
    void Write();

    tcp::socket _socket;
    CServer* _server = nullptr;
    std::string _uuid;
    int _user_uid = 0;
    char _data[MAX_LENGTH]{};
    std::shared_ptr<RecvNode> _recv_head_node;
    std::shared_ptr<RecvNode> _recv_msg_node;
    std::deque<std::shared_ptr<SendNode>> _send_que;
    std::mutex _send_lock;
    bool _b_close = false;
    std::time_t _last_heartbeat = 0;
};
