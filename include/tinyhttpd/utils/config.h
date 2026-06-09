#pragma once

#include <cstddef>
#include <string>

namespace tinyhttpd {

struct Config {
    std::string host = "0.0.0.0";
    int port = 8086;
    std::string documentRoot = "public";
    std::size_t threadCount = 32;
    std::size_t maxHeaderSize = 8192;
    int requestTimeoutMs = 5000;
    int listenBacklog = 512;

    static Config loadFromFile(const std::string& path);
};

}  // namespace tinyhttpd
