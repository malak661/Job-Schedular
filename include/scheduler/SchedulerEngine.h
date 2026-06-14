

#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <mutex>
#include <thread>
#include <atomic>
#include <functional>
#include "models/Job.h"
#include "execution/ThreadPool.h"
 
// Optional callback: called after each job finishes (useful for REST layer later)
using JobCallback = std::function<void(const std::string& jobId, JobStatus newStatus)>;
 
class SchedulerEngine {
public:
    explicit SchedulerEngine(size_t threadPoolSize = 4);
    ~SchedulerEngine();
 
    // ── Job management ────────────────────────────────────────
    bool        addJob(const Job& job);
    bool        removeJob(const std::string& id);
    bool        pauseJob(const std::string& id);
    bool        resumeJob(const std::string& id);
 
    // ── Queries ───────────────────────────────────────────────
    Job*                    findJob(const std::string& id);   // nullptr if not found
    std::vector<Job>        listJobs() const;
 
    // ── Lifecycle ─────────────────────────────────────────────
    void start();   // starts background scheduler loop
    void stop();    // graceful shutdown
 
    // Optional hook for the REST layer to react to status changes
    void setStatusCallback(JobCallback cb) { statusCallback_ = std::move(cb); }
 
    // Disable copy
    SchedulerEngine(const SchedulerEngine&)            = delete;
    SchedulerEngine& operator=(const SchedulerEngine&) = delete;
 
private:
    void schedulerLoop();           // runs in background thread
    void executeJob(Job& job);      // dispatches job to thread pool
 
    // ── State ─────────────────────────────────────────────────
    mutable std::mutex                        jobsMutex_;
    std::unordered_map<std::string, Job>      jobs_;
 
    // threadPool                                threadPool_;
    std::thread                               schedulerThread_;
    std::atomic<bool>                         running_{false};
 
    JobCallback                               statusCallback_;
};
 
