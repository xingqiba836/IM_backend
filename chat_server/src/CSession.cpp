#include "CSession.h"

#include "CServer.h"
#include "ConfigMgr.h"
#include "LogicNode.h"
#include "LogicSystem.h"
#include "RedisMgr.h"
#include "UserMgr.h"
#include "const.h"

#include <boost/uuid/uuid.hpp>
#include <boost/uuid/uuid_generators.hpp>
#include <boost/uuid/uuid_io.hpp>

#include <cstring>
#include <iostream>
#include <utility>
#include <vector>

CSession::CSession(boost::asio::io_context& io_context, CServer* server)
    : _socket(io_context), _server(server)
{
    boost::uuids::uuid uuid = boost::uuids::random_generator()();
    _uuid = boost::uuids::to_string(uuid);
    _recv_head_node = std::make_shared<RecvNode>(HEAD_TOTAL_LEN, 0);
    UpdateHeartbeat();
}

CSession::~CSession()
{
    std::cout << "CSession destruct" << std::endl;
}

tcp::socket& CSession::GetSocket()
{
    return _socket;
}

void CSession::Start()
{
    AsyncReadHead(HEAD_TOTAL_LEN);
}

void CSession::Close()
{
    _b_close = true;
    boost::system::error_code ec;
    _socket.close(ec);
}

void CSession::UpdateHeartbeat()
{
    _last_heartbeat = std::time(nullptr);
}

bool CSession::IsHeartbeatExpired(std::time_t now)
{
    double diff_sec = std::difftime(now, _last_heartbeat);
    if (diff_sec > HEARTBEAT_TIMEOUT_SEC) {
        std::cout << "heartbeat expired, session id is " << _uuid << " uid is " << _user_uid
                  << std::endl;
        return true;
    }
    return false;
}

void CSession::DealExceptionSession()
{
    auto self = shared_from_this();
    if (_user_uid != 0) {
        auto uid_str = std::to_string(_user_uid);
        auto cur = UserMgr::GetInstance()->GetSession(_user_uid);
        // Only clear redis location if this session still owns the uid binding.
        if (cur && cur->GetUuid() == _uuid) {
            std::string to_ip;
            auto self_name = ConfigMgr::Inst()["SelfServer"]["Name"];
            if (RedisMgr::GetInstance()->Get(USERIPPREFIX + uid_str, to_ip) && to_ip == self_name) {
                RedisMgr::GetInstance()->Del(USERIPPREFIX + uid_str);
            }
        }
    }
    _server->ClearSession(_uuid);
}

void CSession::asyncReadFull(
    std::size_t max_length,
    std::function<void(const boost::system::error_code&, std::size_t)> handler)
{
    std::memset(_data, 0, MAX_LENGTH);
    asyncReadLen(0, max_length, std::move(handler));
}

void CSession::asyncReadLen(
    std::size_t read_len, std::size_t total_len,
    std::function<void(const boost::system::error_code&, std::size_t)> handler)
{
    auto self = shared_from_this();
    _socket.async_read_some(
        boost::asio::buffer(_data + read_len, total_len - read_len),
        [read_len, total_len, handler = std::move(handler), self](
            const boost::system::error_code& ec, std::size_t bytes_transferred) {
            if (ec) {
                handler(ec, read_len + bytes_transferred);
                return;
            }

            if (read_len + bytes_transferred >= total_len) {
                handler(ec, read_len + bytes_transferred);
                return;
            }

            self->asyncReadLen(read_len + bytes_transferred, total_len, handler);
        });
}

void CSession::AsyncReadHead(int total_len)
{
    auto self = shared_from_this();
    asyncReadFull(total_len, [self, this, total_len](const boost::system::error_code& ec,
                                                    std::size_t bytes_transfered) {
        try {
            if (ec) {
                std::cout << "handle read failed, error is " << ec.message() << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            if (!_server->CheckValid(_uuid)) {
                Close();
                return;
            }

            if (bytes_transfered < static_cast<std::size_t>(total_len)) {
                std::cout << "read length not match, read [" << bytes_transfered << "] , total ["
                          << total_len << "]" << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            _recv_head_node->Clear();
            std::memcpy(_recv_head_node->_data, _data, bytes_transfered);

            short msg_id = 0;
            std::memcpy(&msg_id, _recv_head_node->_data, HEAD_ID_LEN);
            msg_id = boost::asio::detail::socket_ops::network_to_host_short(msg_id);
            std::cout << "msg_id is " << msg_id << std::endl;

            if (msg_id > MAX_LENGTH) {
                std::cout << "invalid msg_id is " << msg_id << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            short msg_len = 0;
            std::memcpy(&msg_len, _recv_head_node->_data + HEAD_ID_LEN, HEAD_DATA_LEN);
            msg_len = boost::asio::detail::socket_ops::network_to_host_short(msg_len);
            std::cout << "msg_len is " << msg_len << std::endl;

            if (msg_len > MAX_LENGTH) {
                std::cout << "invalid data length is " << msg_len << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            _recv_msg_node = std::make_shared<RecvNode>(msg_len, msg_id);
            AsyncReadBody(msg_len);
        } catch (std::exception& e) {
            std::cout << "Exception code is " << e.what() << std::endl;
        }
    });
}

void CSession::AsyncReadBody(int total_len)
{
    auto self = shared_from_this();
    asyncReadFull(total_len, [self, this, total_len](const boost::system::error_code& ec,
                                                     std::size_t bytes_transfered) {
        try {
            if (ec) {
                std::cout << "handle read failed, error is " << ec.message() << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            if (!_server->CheckValid(_uuid)) {
                Close();
                return;
            }

            if (bytes_transfered < static_cast<std::size_t>(total_len)) {
                std::cout << "read length not match, read [" << bytes_transfered << "] , total ["
                          << total_len << "]" << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            std::memcpy(_recv_msg_node->_data, _data, bytes_transfered);
            _recv_msg_node->_cur_len += static_cast<short>(bytes_transfered);
            _recv_msg_node->_data[_recv_msg_node->_total_len] = '\0';
            std::cout << "receive data is " << _recv_msg_node->_data << std::endl;

            UpdateHeartbeat();
            LogicSystem::GetInstance()->PostMsgToQue(
                std::make_shared<LogicNode>(shared_from_this(), _recv_msg_node));
            AsyncReadHead(HEAD_TOTAL_LEN);
        } catch (std::exception& e) {
            std::cout << "Exception code is " << e.what() << std::endl;
        }
    });
}

void CSession::Send(const std::string& msg, short msgid)
{
    std::lock_guard<std::mutex> lock(_send_lock);
    if (_b_close) {
        return;
    }
    std::size_t send_data_size = msg.length();
    auto sendnode = std::make_shared<SendNode>(msg.c_str(), static_cast<short>(send_data_size), msgid);
    _send_que.push_back(sendnode);
    if (_send_que.size() > 1) {
        return;
    }
    Write();
}

void CSession::Write()
{
    auto self = shared_from_this();
    auto& sendnode = _send_que.front();
    short msg_id = sendnode->_msg_id;
    short msg_len = sendnode->_total_len;
    short msg_id_net = boost::asio::detail::socket_ops::host_to_network_short(msg_id);
    short msg_len_net = boost::asio::detail::socket_ops::host_to_network_short(msg_len);

    std::vector<boost::asio::const_buffer> buffers;
    buffers.push_back(boost::asio::buffer(&msg_id_net, HEAD_ID_LEN));
    buffers.push_back(boost::asio::buffer(&msg_len_net, HEAD_DATA_LEN));
    buffers.push_back(boost::asio::buffer(sendnode->_data, msg_len));

    boost::asio::async_write(
        _socket, buffers,
        [self, this](const boost::system::error_code& ec, std::size_t /*bytes_transferred*/) {
            if (ec) {
                std::cout << "send failed, error is " << ec.message() << std::endl;
                Close();
                DealExceptionSession();
                return;
            }

            std::lock_guard<std::mutex> lock(_send_lock);
            _send_que.pop_front();
            if (!_send_que.empty()) {
                Write();
            }
        });
}
