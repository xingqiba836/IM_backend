#pragma once

#include "CSession.h"
#include "MsgNode.h"

#include <memory>

class LogicNode {
public:
    LogicNode(std::shared_ptr<CSession> session, std::shared_ptr<RecvNode> recvnode)
        : _session(std::move(session)), _recvnode(std::move(recvnode))
    {
    }

    std::shared_ptr<CSession> _session;
    std::shared_ptr<RecvNode> _recvnode;
};
