#pragma once

#include <string>
#include <unordered_map>

namespace tinyhttpd {

struct HttpRequest {
    std::string method;
    std::string path;
    std::string target;
    std::string queryString;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::unordered_map<std::string, std::string> queryParams;
};

}  // namespace tinyhttpd
