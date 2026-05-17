#pragma once

#include "Singleton.h"
#include "const.h"

#include <functional>
#include <unordered_map>
#include <memory>
#include <string>

class HttpConnection;

using HttpHandler = std::function<void(std::shared_ptr<HttpConnection>)>;

class LogicSystem : public Singleton<LogicSystem> {
    friend class Singleton<LogicSystem>;

public:
    ~LogicSystem();
    bool HandleGet(std::string path, std::shared_ptr<HttpConnection> con);
    bool HandlePost(std::string path, std::shared_ptr<HttpConnection> con);
    void RegGet(std::string url, HttpHandler handler);
    void RegPost(std::string url, HttpHandler handler);

private:
    LogicSystem();

    std::unordered_map<std::string, HttpHandler> _post_handlers;
    std::unordered_map<std::string, HttpHandler> _get_handlers;
};
