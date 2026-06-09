#include "tinyhttpd/core/thread_pool.h"

#include <stdexcept>

namespace tinyhttpd {

ThreadPool::ThreadPool(std::size_t workerCount) {
    if (workerCount == 0) {
        throw std::invalid_argument("workerCount must be greater than zero");
    }

    workers_.reserve(workerCount);
    for (std::size_t i = 0; i < workerCount; ++i) {
        workers_.emplace_back([this]() { workerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stopped_ = true;
    }
    cv_.notify_all();

    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_) {
            return;
        }
        tasks_.push(std::move(task));
    }
    cv_.notify_one();
}

std::size_t ThreadPool::workerCount() const {
    return workers_.size();
}

std::size_t ThreadPool::pendingTaskCount() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return tasks_.size();
}

unsigned long long ThreadPool::completedTaskCount() const {
    return completedTasks_.load(std::memory_order_relaxed);
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this]() { return stopped_ || !tasks_.empty(); });

            if (stopped_ && tasks_.empty()) {
                return;
            }

            task = std::move(tasks_.front());
            tasks_.pop();
        }

        task();
        completedTasks_.fetch_add(1, std::memory_order_relaxed);
    }
}

}  // namespace tinyhttpd
