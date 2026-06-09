#pragma once

#include <condition_variable>
#include <atomic>
#include <cstddef>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace tinyhttpd {

class ThreadPool {
public:
    explicit ThreadPool(std::size_t workerCount);
    ~ThreadPool();

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

    void enqueue(std::function<void()> task);
    std::size_t workerCount() const;
    std::size_t pendingTaskCount() const;
    unsigned long long completedTaskCount() const;

private:
    void workerLoop();

    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::atomic<unsigned long long> completedTasks_{0};
    bool stopped_ = false;
};

}  // namespace tinyhttpd
