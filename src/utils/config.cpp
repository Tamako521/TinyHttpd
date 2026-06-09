#include "tinyhttpd/utils/config.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace tinyhttpd {
namespace {

std::string trim(const std::string& text) {
    auto begin = text.begin();
    while (begin != text.end() && std::isspace(static_cast<unsigned char>(*begin))) {
        ++begin;
    }

    auto end = text.end();
    while (end != begin && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
        --end;
    }

    return std::string(begin, end);
}

std::size_t parseSize(const std::string& value, std::size_t fallback) {
    try {
        return static_cast<std::size_t>(std::stoull(value));
    } catch (...) {
        return fallback;
    }
}

int parseInt(const std::string& value, int fallback) {
    try {
        return std::stoi(value);
    } catch (...) {
        return fallback;
    }
}

}  // namespace

Config Config::loadFromFile(const std::string& path) {
    Config config;
    std::ifstream file(path);
    if (!file) {
        return config;
    }

    std::string line;
    while (std::getline(file, line)) {
        auto commentPos = line.find('#');
        if (commentPos != std::string::npos) {
            line = line.substr(0, commentPos);
        }

        auto equalPos = line.find('=');
        if (equalPos == std::string::npos) {
            continue;
        }

        const std::string key = trim(line.substr(0, equalPos));
        const std::string value = trim(line.substr(equalPos + 1));
        if (key.empty() || value.empty()) {
            continue;
        }

        if (key == "host") {
            config.host = value;
        } else if (key == "port") {
            config.port = parseInt(value, config.port);
        } else if (key == "document_root") {
            config.documentRoot = value;
        } else if (key == "thread_count") {
            config.threadCount = std::max<std::size_t>(1, parseSize(value, config.threadCount));
        } else if (key == "max_header_size") {
            config.maxHeaderSize = std::max<std::size_t>(1024, parseSize(value, config.maxHeaderSize));
        } else if (key == "request_timeout_ms") {
            config.requestTimeoutMs = std::max(500, parseInt(value, config.requestTimeoutMs));
        } else if (key == "listen_backlog") {
            config.listenBacklog = std::max(1, parseInt(value, config.listenBacklog));
        }
    }

    return config;
}

}  // namespace tinyhttpd
