#include "scheduler/SchedulerEngine.h"
#include "scheduler/CronParser.h"
#include <iostream>
#include <chrono>
#include <cstdlib>   // system()

// ── Constructor / Destructor ──────────────────────────────────────────────────

// SchedulerEngine::SchedulerEngine(size_t threadPoolSize)
//     : threadPool_(threadPoolSize) {}

SchedulerEngine::~SchedulerEngine() {
    stop();
}

// ── Lifecycle ─────────────────────────────────────────────────────────────────

void SchedulerEngine::start() {
    if (running_.load()) return;
    running_.store(true);
    schedulerThread_ = std::thread([this] { schedulerLoop(); });
    std::cout << "[SchedulerEngine] Started.\n";
}

void SchedulerEngine::stop() {
    if (!running_.load()) return;
    running_.store(false);
    if (schedulerThread_.joinable()) schedulerThread_.join();
    std::cout << "[SchedulerEngine] Stopped.\n";
}

// ── Job management ────────────────────────────────────────────────────────────

bool SchedulerEngine::addJob(const Job& job) {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    if (jobs_.count(job.id)) {
        std::cerr << "[SchedulerEngine] Job ID already exists: " << job.id << "\n";
        return false;
    }
    jobs_[job.id] = job;
    std::cout << "[SchedulerEngine] Added job: " << job.id
              << " (" << job.name << ")\n";
    return true;
}

bool SchedulerEngine::removeJob(const std::string& id) {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    auto it = jobs_.find(id);
    if (it == jobs_.end()) return false;
    it->second.status = JobStatus::CANCELLED;
    jobs_.erase(it);
    std::cout << "[SchedulerEngine] Removed job: " << id << "\n";
    return true;
}

bool SchedulerEngine::pauseJob(const std::string& id) {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    auto it = jobs_.find(id);
    if (it == jobs_.end()) return false;
    if (it->second.status == JobStatus::RUNNING) return false;
    it->second.status = JobStatus::PAUSED;
    std::cout << "[SchedulerEngine] Paused job: " << id << "\n";
    return true;
}

bool SchedulerEngine::resumeJob(const std::string& id) {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    auto it = jobs_.find(id);
    if (it == jobs_.end()) return false;
    if (it->second.status != JobStatus::PAUSED) return false;
    it->second.status = JobStatus::ACTIVE;
    std::cout << "[SchedulerEngine] Resumed job: " << id << "\n";
    return true;
}

// ── Queries ───────────────────────────────────────────────────────────────────

Job* SchedulerEngine::findJob(const std::string& id) {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    auto it = jobs_.find(id);
    return it != jobs_.end() ? &it->second : nullptr;
}

std::vector<Job> SchedulerEngine::listJobs() const {
    std::lock_guard<std::mutex> lock(jobsMutex_);
    std::vector<Job> result;
    result.reserve(jobs_.size());
    for (const auto& [id, job] : jobs_) {
        result.push_back(job);
    }
    return result;
}

// ── Scheduler loop ────────────────────────────────────────────────────────────

void SchedulerEngine::schedulerLoop() {
    while (running_.load()) {
        {
            std::lock_guard<std::mutex> lock(jobsMutex_);
            for (auto& [id, job] : jobs_) {
                if (job.isDue()) {
                    executeJob(job);
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

// ── Job execution ─────────────────────────────────────────────────────────────

     // this function should handle // ── Failure / retry logic ─────────────────────────