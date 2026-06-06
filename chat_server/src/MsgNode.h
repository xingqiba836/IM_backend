#pragma once

#include <cstring>

class MsgNode {
public:
    explicit MsgNode(short max_len) : _total_len(max_len), _cur_len(0)
    {
        _data = new char[_total_len + 1];
        _data[_total_len] = '\0';
    }

    virtual ~MsgNode() { delete[] _data; }

    void Clear()
    {
        std::memset(_data, 0, _total_len);
        _cur_len = 0;
    }

    char* _data = nullptr;
    short _total_len = 0;
    short _cur_len = 0;
};

class RecvNode : public MsgNode {
public:
    RecvNode(short max_len, short msg_id) : MsgNode(max_len), _msg_id(msg_id) {}

    short _msg_id = 0;
};

class SendNode : public MsgNode {
public:
    SendNode(const char* msg, short max_len, short msg_id) : MsgNode(max_len), _msg_id(msg_id)
    {
        std::memcpy(_data, msg, max_len);
        _cur_len = max_len;
    }

    short _msg_id = 0;
};
