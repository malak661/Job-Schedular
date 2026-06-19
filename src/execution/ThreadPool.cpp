#include "execution/ThreadPool.h"
#include <stdexcept>

ThreadPool::ThreadPool(size_t numThreads) {
    for (size_t i = 0; i < numThreads; ++i) {
        workers_.emplace_back([this] { workerLoop(); });
    }
}

ThreadPool::~ThreadPool() {
    stop_.store(true);
    cv_.notify_all();          // wake all sleeping workers
    for (auto& t : workers_) {
        if (t.joinable()) t.join();
    }
}

void ThreadPool::submit(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(queueMutex_);
        if (stop_.load()) {
            throw std::runtime_error("ThreadPool is stopped; cannot submit tasks.");
        }
        taskQueue_.push(std::move(task));
    }
    cv_.notify_one();          // wake one idle worker
}

void ThreadPool::workerLoop() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(queueMutex_);
            // Sleep until there is work or the pool is stopping
            cv_.wait(lock, [this] {
                return stop_.load() || !taskQueue_.empty();
            });

            if (stop_.load() && taskQueue_.empty()) return;

            task = std::move(taskQueue_.front());
            taskQueue_.pop();
        }
        // Execute outside the lock so other workers can grab tasks
        task();
    }
}