#include "tinyhttpd/core/server.h"

#include "tinyhttpd/http/http_parser.h"
#include "tinyhttpd/utils/logger.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace tinyhttpd {
namespace {

class ConnectionCounter {
public:
    ConnectionCounter(std::atomic<unsigned long long>& active,
                      std::atomic<unsigned long long>& peak)
        : active_(active), peak_(peak) {
        const auto current = active_.fetch_add(1, std::memory_order_relaxed) + 1;
        updatePeak(current);
    }

    ~ConnectionCounter() {
        active_.fetch_sub(1, std::memory_order_relaxed);
    }

private:
    void updatePeak(unsigned long long current) {
        auto observed = peak_.load(std::memory_order_relaxed);
        while (current > observed &&
               !peak_.compare_exchange_weak(observed, current, std::memory_order_relaxed)) {
        }
    }

    std::atomic<unsigned long long>& active_;
    std::atomic<unsigned long long>& peak_;
};

void closeSocket(SocketHandle socket) {
    if (socket != invalidSocket) {
#ifdef _WIN32
        closesocket(socket);
#else
        close(socket);
#endif
    }
}

bool sendAll(SocketHandle socket, const std::string& data) {
    std::size_t sentTotal = 0;
    while (sentTotal < data.size()) {
        const int remaining = static_cast<int>(data.size() - sentTotal);
        const int sent = send(socket, data.data() + sentTotal, remaining, 0);
        if (sent == socketError || sent == 0) {
            return false;
        }
        sentTotal += static_cast<std::size_t>(sent);
    }
    return true;
}

std::string endpointOf(sockaddr_in address) {
    char ipText[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &address.sin_addr, ipText, sizeof(ipText));

    std::ostringstream oss;
    oss << ipText << ":" << ntohs(address.sin_port);
    return oss.str();
}

std::string jsonEscape(const std::string& value) {
    std::string output;
    output.reserve(value.size());
    for (char ch : value) {
        if (ch == '"' || ch == '\\') {
            output.push_back('\\');
            output.push_back(ch);
        } else if (ch == '\n') {
            output += "\\n";
        } else if (ch == '\r') {
            output += "\\r";
        } else {
            output.push_back(ch);
        }
    }
    return output;
}

int parseQueryInt(const HttpRequest& request, const std::string& name, int fallback) {
    const auto it = request.queryParams.find(name);
    if (it == request.queryParams.end()) {
        return fallback;
    }

    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

int clampInt(int value, int minValue, int maxValue) {
    if (value < minValue) {
        return minValue;
    }
    if (value > maxValue) {
        return maxValue;
    }
    return value;
}

std::string isoTimeNow() {
    const auto now = std::chrono::system_clock::now();
    const auto time = std::chrono::system_clock::to_time_t(now);
    std::tm localTime{};

#if defined(_WIN32)
    localtime_s(&localTime, &time);
#else
    localtime_r(&time, &localTime);
#endif

    std::ostringstream oss;
    oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string headersToJson(const HttpRequest& request) {
    std::ostringstream body;
    body << "{";
    bool first = true;
    for (const auto& [name, value] : request.headers) {
        if (!first) {
            body << ",";
        }
        body << "\"" << jsonEscape(name) << "\":\"" << jsonEscape(value) << "\"";
        first = false;
    }
    body << "}";
    return body.str();
}

}  // namespace

Server::Server(Config config)
    : config_(std::move(config)),
      threadPool_(config_.threadCount),
      staticFiles_(config_.documentRoot),
      startedAt_(std::chrono::steady_clock::now()) {}

Server::~Server() {
    closeListeningSocket();
}

void Server::start() {
    setupListeningSocket();

    std::ostringstream message;
    message << "TinyHttpd started at http://localhost:" << config_.port
            << " with " << config_.threadCount << " worker threads";
    Logger::instance().info(message.str());

    acceptLoop();
}

void Server::setupListeningSocket() {
    listenSocket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket_ == invalidSocket) {
        throw std::runtime_error("failed to create listen socket");
    }

#ifdef _WIN32
    BOOL reuse = TRUE;
#else
    int reuse = 1;
#endif
    setsockopt(listenSocket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(config_.port));

    if (config_.host == "0.0.0.0") {
        address.sin_addr.s_addr = htonl(INADDR_ANY);
    } else if (inet_pton(AF_INET, config_.host.c_str(), &address.sin_addr) != 1) {
        throw std::runtime_error("invalid host in config");
    }

    if (bind(listenSocket_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == socketError) {
        throw std::runtime_error("failed to bind listen socket");
    }

    if (listen(listenSocket_, config_.listenBacklog) == socketError) {
        throw std::runtime_error("failed to listen");
    }
}

void Server::acceptLoop() {
    while (true) {
        sockaddr_in clientAddress{};
        SocketLength addressLength = sizeof(clientAddress);
        SocketHandle clientSocket = accept(listenSocket_, reinterpret_cast<sockaddr*>(&clientAddress), &addressLength);
        if (clientSocket == invalidSocket) {
            Logger::instance().error("accept failed");
            continue;
        }

        const std::string endpoint = endpointOf(clientAddress);
        threadPool_.enqueue([this, clientSocket, endpoint]() {
            Logger::instance().info("accepted " + endpoint);
            handleClient(clientSocket, endpoint);
        });
    }
}

void Server::handleClient(SocketHandle clientSocket, std::string endpoint) {
    ConnectionCounter connectionCounter(activeConnections_, peakActiveConnections_);
    const auto started = std::chrono::steady_clock::now();

    const int timeoutMs = config_.requestTimeoutMs;
#ifdef _WIN32
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
    setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
#else
    timeval timeout{};
    timeout.tv_sec = timeoutMs / 1000;
    timeout.tv_usec = (timeoutMs % 1000) * 1000;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(clientSocket, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
#endif

    std::string rawRequest;
    char buffer[2048];
    while (rawRequest.find("\r\n\r\n") == std::string::npos) {
        const int received = recv(clientSocket, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            closeSocket(clientSocket);
            return;
        }

        rawRequest.append(buffer, buffer + received);
        if (rawRequest.size() > config_.maxHeaderSize) {
            auto response = HttpResponse::text(400, "Bad Request", "400 Bad Request\n");
            sendAll(clientSocket, response.toString());
            closeSocket(clientSocket);
            Logger::instance().error(endpoint + " header too large -> 400");
            return;
        }
    }

    const auto request = parseHttpRequest(rawRequest);
    if (request) {
        totalRequests_.fetch_add(1, std::memory_order_relaxed);
    }

    HttpResponse response = request ? dispatch(*request)
                                    : HttpResponse::text(400, "Bad Request", "400 Bad Request\n");

    const bool includeBody = !request || request->method != "HEAD";
    sendAll(clientSocket, response.toString(includeBody));
    closeSocket(clientSocket);

    const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - started).count();
    if (request) {
        std::ostringstream log;
        log << endpoint << " " << request->method << " " << request->target
            << " -> " << response.statusCode() << " " << elapsed << "ms";
        Logger::instance().info(log.str());
        recordAccess(endpoint, request->method, request->target, response.statusCode(), elapsed);
    } else {
        Logger::instance().error(endpoint + " bad request -> 400");
        recordAccess(endpoint, "-", "-", response.statusCode(), elapsed);
    }
}

HttpResponse Server::dispatch(const HttpRequest& request) const {
    if (request.method != "GET" && request.method != "HEAD") {
        return HttpResponse::text(405, "Method Not Allowed", "405 Method Not Allowed\n");
    }

    if (request.path.rfind("/api/", 0) == 0) {
        return handleApi(request);
    }

    return staticFiles_.serve(request);
}

HttpResponse Server::handleApi(const HttpRequest& request) const {
    if (request.path == "/api/status") {
        const auto uptime = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - startedAt_).count();

        std::ostringstream body;
        body << "{"
             << "\"name\":\"TinyHttpd\","
             << "\"status\":\"running\","
             << "\"uptime_seconds\":" << uptime << ","
             << "\"thread_count\":" << config_.threadCount << ","
             << "\"worker_count\":" << threadPool_.workerCount() << ","
             << "\"pending_tasks\":" << threadPool_.pendingTaskCount() << ","
             << "\"completed_tasks\":" << threadPool_.completedTaskCount() << ","
             << "\"total_requests\":" << totalRequests_.load(std::memory_order_relaxed) << ","
             << "\"active_connections\":" << activeConnections_.load(std::memory_order_relaxed) << ","
             << "\"peak_active_connections\":" << peakActiveConnections_.load(std::memory_order_relaxed) << ","
             << "\"document_root\":\"" << jsonEscape(config_.documentRoot) << "\","
             << "\"request_timeout_ms\":" << config_.requestTimeoutMs << ","
             << "\"listen_backlog\":" << config_.listenBacklog
             << "}";
        return HttpResponse::json(200, "OK", body.str());
    }

    if (request.path == "/api/time") {
        const auto now = std::chrono::system_clock::now();
        const auto time = std::chrono::system_clock::to_time_t(now);
        std::ostringstream body;
        body << "{"
             << "\"unix_time\":" << static_cast<long long>(time) << ","
             << "\"local_time\":\"" << isoTimeNow() << "\""
             << "}";
        return HttpResponse::json(200, "OK", body.str());
    }

    if (request.path == "/api/sleep") {
        const int delayMs = clampInt(parseQueryInt(request, "ms", 800), 0, 3000);
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));

        std::ostringstream body;
        body << "{\"message\":\"sleep finished\",\"delay_ms\":" << delayMs << "}";
        return HttpResponse::json(200, "OK", body.str());
    }

    if (request.path == "/api/echo-path") {
        std::ostringstream body;
        body << "{"
             << "\"target\":\"" << jsonEscape(request.target) << "\","
             << "\"path\":\"" << jsonEscape(request.path) << "\","
             << "\"query\":\"" << jsonEscape(request.queryString) << "\""
             << "}";
        return HttpResponse::json(200, "OK", body.str());
    }

    if (request.path == "/api/headers") {
        return HttpResponse::json(200, "OK", headersToJson(request));
    }

    if (request.path == "/api/config") {
        std::ostringstream body;
        body << "{"
             << "\"host\":\"" << jsonEscape(config_.host) << "\","
             << "\"port\":" << config_.port << ","
             << "\"document_root\":\"" << jsonEscape(config_.documentRoot) << "\","
             << "\"thread_count\":" << config_.threadCount << ","
             << "\"worker_count\":" << threadPool_.workerCount() << ","
             << "\"max_header_size\":" << config_.maxHeaderSize << ","
             << "\"request_timeout_ms\":" << config_.requestTimeoutMs << ","
             << "\"listen_backlog\":" << config_.listenBacklog
             << "}";
        return HttpResponse::json(200, "OK", body.str());
    }

    if (request.path == "/api/files") {
        return HttpResponse::json(200, "OK", staticFiles_.listFilesJson());
    }

    if (request.path == "/api/file-info") {
        const auto it = request.queryParams.find("path");
        const std::string path = it == request.queryParams.end() ? "/" : it->second;
        return HttpResponse::json(200, "OK", staticFiles_.fileInfoJson(path));
    }

    if (request.path == "/api/recent") {
        return HttpResponse::json(200, "OK", recentRequestsJson());
    }

    if (request.path == "/api/routes") {
        return HttpResponse::json(200, "OK",
            "{\"routes\":["
            "\"/api/status\","
            "\"/api/time\","
            "\"/api/sleep?ms=800\","
            "\"/api/echo-path?name=tiny\","
            "\"/api/headers\","
            "\"/api/config\","
            "\"/api/files\","
            "\"/api/file-info?path=/index.html\","
            "\"/api/recent\","
            "\"/api/routes\""
            "]}");
    }

    return HttpResponse::text(404, "Not Found", "404 Not Found\n");
}

void Server::recordAccess(const std::string& endpoint,
                          const std::string& method,
                          const std::string& target,
                          int statusCode,
                          long long durationMs) {
    std::lock_guard<std::mutex> lock(recentMutex_);
    recentRequests_.push_front({endpoint, method, target, statusCode, durationMs});

    constexpr std::size_t maxRecentRequests = 20;
    while (recentRequests_.size() > maxRecentRequests) {
        recentRequests_.pop_back();
    }
}

std::string Server::recentRequestsJson() const {
    std::lock_guard<std::mutex> lock(recentMutex_);

    std::ostringstream body;
    body << "{\"recent\":[";

    bool first = true;
    for (const auto& item : recentRequests_) {
        if (!first) {
            body << ",";
        }

        body << "{"
             << "\"endpoint\":\"" << jsonEscape(item.endpoint) << "\","
             << "\"method\":\"" << jsonEscape(item.method) << "\","
             << "\"target\":\"" << jsonEscape(item.target) << "\","
             << "\"status\":" << item.statusCode << ","
             << "\"duration_ms\":" << item.durationMs
             << "}";
        first = false;
    }

    body << "]}";
    return body.str();
}

void Server::closeListeningSocket() {
    if (listenSocket_ != invalidSocket) {
        closeSocket(listenSocket_);
        listenSocket_ = invalidSocket;
    }
}

}  // namespace tinyhttpd
