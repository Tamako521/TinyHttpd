#pragma once

#include "tinyhttpd/core/thread_pool.h"
#include "tinyhttpd/net/socket_types.h"
#include "tinyhttpd/static/static_file_handler.h"
#include "tinyhttpd/utils/config.h"

#include <atomic>
#include <chrono>
#include <deque>
#include <mutex>
#include <string>

namespace tinyhttpd {

class Server {
public:
    explicit Server(Config config);
    ~Server();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    void start();

private:
    void setupListeningSocket();
    void acceptLoop();
    void handleClient(SocketHandle clientSocket, std::string endpoint);
    HttpResponse dispatch(const HttpRequest& request) const;
    HttpResponse handleApi(const HttpRequest& request) const;
    void recordAccess(const std::string& endpoint,
                      const std::string& method,
                      const std::string& target,
                      int statusCode,
                      long long durationMs);
    std::string recentRequestsJson() const;
    void closeListeningSocket();

    struct AccessRecord {
        std::string endpoint;
        std::string method;
        std::string target;
        int statusCode = 0;
        long long durationMs = 0;
    };

    Config config_;
    ThreadPool threadPool_;
    StaticFileHandler staticFiles_;
    std::chrono::steady_clock::time_point startedAt_;
    mutable std::atomic<unsigned long long> totalRequests_{0};
    mutable std::atomic<unsigned long long> activeConnections_{0};
    mutable std::atomic<unsigned long long> peakActiveConnections_{0};
    mutable std::mutex recentMutex_;
    std::deque<AccessRecord> recentRequests_;
    SocketHandle listenSocket_ = invalidSocket;
};

}  // namespace tinyhttpd
