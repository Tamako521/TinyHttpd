#pragma once

#include <mutex>
#include <string>

namespace tinyhttpd {

class Logger {
public:
    static Logger& instance();

    void info(const std::string& message);
    void error(const std::string& message);

private:
    Logger() = default;
    void write(const std::string& level, const std::string& message);

    std::mutex mutex_;
};

}  // namespace tinyhttpd
