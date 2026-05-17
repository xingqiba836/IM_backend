#include "http_util.h"

std::string RequestPath(std::string_view target)
{
    std::string path(target);
    auto query_pos = path.find('?');
    if (query_pos != std::string::npos) {
        path.resize(query_pos);
    }
    return path;
}
