#pragma once
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

class ThreadPool {
public:
    explicit ThreadPool(size_t numThreads = 4);
    ~ThreadPool();

    // Submit a job; returns immediately (non-blocking)
    void submit(std::function<void()> task);

    // Disable copy
    ThreadPool(const ThreadPool&)            = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

private:
    void workerLoop();

    std::vector<std::thread>          workers_;
    std::queue<std::function<void()>> taskQueue_;
    std::mutex                        queueMutex_;
    std::condition_variable           cv_;
    std::atomic<bool>                 stop_{false};
};