#pragma once

#include <boost/asio.hpp>
#include <boost/beast.hpp>
#include <boost/beast/http.hpp>
#include "error_codes.h"

#include <json/json.h>
#include <json/reader.h>
#include <json/value.h>

class ConfigMgr;
extern ConfigMgr gCfgMgr;

namespace beast = boost::beast;
namespace http = beast::http;
namespace net = boost::asio;
using tcp = boost::asio::ip::tcp;
