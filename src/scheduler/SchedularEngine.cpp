#include "scheduler/SchedulerEngine.h"
#include "scheduler/CronParser.h"
#include <iostream>
#include <chrono>
#include <cstdlib>   // system()

// ── Constructor / Destructor ──────────────────────────────────────────────────

SchedulerEngine::SchedulerEngine(size_t threadPoolSize)
    : threadPool_(threadPoolSize) {}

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
    if (statusCallback_) statusCallback_(job.id, JobStatus::ACTIVE);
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

void SchedulerEngine::executeJob(Job& job) {
    job.status    = JobStatus::RUNNING;
    job.lastRunAt = std::chrono::system_clock::now();

    // Capture everything needed before releasing the lock
    std::string  jobId       = job.id;
    std::string  jobName     = job.name;
    std::string  command     = job.command;
    ScheduleType schedType   = job.scheduleType;
    int          intervalSec = job.intervalSeconds;
    std::string  cronExpr    = job.cronExpression;
    RetryPolicy  retryPol    = job.retryPolicy;
    int          currentRetry = job.retryCount;

    // Prevent the scheduler loop from re-dispatching a ONE_TIME job
    // before the worker thread has a chance to run
    if (schedType == ScheduleType::ONE_TIME) {
        job.status = JobStatus::COMPLETED;  // worker will set FAILED if needed
    }

    threadPool_.submit([this, jobId, jobName, command,
                        schedType, intervalSec, cronExpr,
                        retryPol, currentRetry]() {

        std::cout << "[Worker] Running job: " << jobId
                  << " (" << jobName << ") cmd=\"" << command << "\"\n";

        int  ret     = std::system(command.c_str());
        bool success = (ret == 0);

        std::lock_guard<std::mutex> lock(jobsMutex_);
        auto it = jobs_.find(jobId);
        if (it == jobs_.end()) return;   // deleted while running
        Job& j = it->second;

        if (success) {
            j.retryCount = 0;

            if (schedType == ScheduleType::ONE_TIME) {
                // ── One-time: mark done ───────────────────────
                j.status = JobStatus::COMPLETED;
                std::cout << "[Worker] COMPLETED: " << jobId << "\n";
                if (statusCallback_) statusCallback_(jobId, JobStatus::COMPLETED);

            } else if (schedType == ScheduleType::INTERVAL) {
                // ── Interval: reschedule N seconds from now ───
                j.nextRunTime = std::chrono::system_clock::now()
                              + std::chrono::seconds(intervalSec);
                j.status = JobStatus::ACTIVE;
                std::cout << "[Worker] COMPLETED, rescheduled in "
                          << intervalSec << "s: " << jobId << "\n";
                if (statusCallback_) statusCallback_(jobId, JobStatus::ACTIVE);

            } else if (schedType == ScheduleType::CRON) {
                // ── Cron: compute next firing time ────────────
                try {
                    j.nextRunTime = CronParser::nextRun(cronExpr);
                    j.status = JobStatus::ACTIVE;
                    std::cout << "[Worker] COMPLETED, next cron run scheduled: "
                              << jobId << "\n";
                    if (statusCallback_) statusCallback_(jobId, JobStatus::ACTIVE);
                } catch (const std::exception& e) {
                    j.status = JobStatus::FAILED;
                    std::cerr << "[Worker] Cron reschedule error: " << e.what() << "\n";
                    if (statusCallback_) statusCallback_(jobId, JobStatus::FAILED);
                }
            }

        } else {
            // ── Failure / retry logic ─────────────────────────
            if (currentRetry < retryPol.maxRetries) {
                j.retryCount++;
                j.nextRunTime = std::chrono::system_clock::now()
                              + std::chrono::seconds(retryPol.retryDelaySec);
                j.status = JobStatus::ACTIVE;
                std::cout << "[Worker] FAILED – retry " << j.retryCount
                          << "/" << retryPol.maxRetries
                          << " in " << retryPol.retryDelaySec << "s: "
                          << jobId << "\n";
                if (statusCallback_) statusCallback_(jobId, JobStatus::ACTIVE);
            } else {
                j.status = JobStatus::FAILED;
                std::cout << "[Worker] FAILED – no retries left: " << jobId << "\n";
                if (statusCallback_) statusCallback_(jobId, JobStatus::FAILED);
            }
        }
    });
}