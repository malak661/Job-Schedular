#pragma once
#include <string>
#include <chrono>
#include <functional>
#include "JobStatus.h"
#include "ScheduleType.h"

using TimePoint = std::chrono::system_clock::time_point;

struct RetryPolicy {
    int maxRetries   = 0;       
    int retryDelaySec = 5;     
};

class Job {
public:
   
    std::string   id;
    std::string   name;

   
    ScheduleType  scheduleType  = ScheduleType::ONE_TIME;
    TimePoint     nextRunTime;          
    int           intervalSeconds = 0; 
    std::string   cronExpression;     

    // ── Execution target ──────────────────────────────────────
    // A simple command string (e.g. "echo hello") that will be
    // passed to system(). Replace with a real executor later.
    std::string   command;

    // ── Lifecycle ─────────────────────────────────────────────
    JobStatus     status      = JobStatus::ACTIVE;
    int           retryCount  = 0;
    RetryPolicy   retryPolicy;

    // ── Timestamps ────────────────────────────────────────────
    TimePoint     createdAt;
    TimePoint     lastRunAt;

    // ── Constructors ──────────────────────────────────────────
    Job() = default;

    Job(const std::string& id_,
        const std::string& name_,
        ScheduleType       type_,
        const std::string& command_,
        TimePoint          nextRun_)
        : id(id_), name(name_), scheduleType(type_),
          nextRunTime(nextRun_), command(command_),
          createdAt(std::chrono::system_clock::now()) {}

    // ── Helpers ───────────────────────────────────────────────
    bool isDue() const {
        return status == JobStatus::ACTIVE &&
               std::chrono::system_clock::now() >= nextRunTime;
    }

    bool isRecurring() const {
        return scheduleType == ScheduleType::INTERVAL ||
               scheduleType == ScheduleType::CRON;
    }
};