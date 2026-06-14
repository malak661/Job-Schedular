#pragma once
#include <string>

enum class JobStatus {
    ACTIVE,
    PAUSED,
    RUNNING,
    COMPLETED,
    FAILED,
    CANCELLED
};

inline std::string jobStatusToString(JobStatus status) {
    switch (status) {
        case JobStatus::ACTIVE:    return "active";
        case JobStatus::PAUSED:    return "paused";
        case JobStatus::RUNNING:   return "running";
        case JobStatus::COMPLETED: return "completed";
        case JobStatus::FAILED:    return "failed";
        case JobStatus::CANCELLED: return "cancelled";
        default:                   return "unknown";
    }
}

inline JobStatus jobStatusFromString(const std::string& s) {
    if (s == "active")    return JobStatus::ACTIVE;
    if (s == "paused")    return JobStatus::PAUSED;
    if (s == "running")   return JobStatus::RUNNING;
    if (s == "completed") return JobStatus::COMPLETED;
    if (s == "failed")    return JobStatus::FAILED;
    if (s == "cancelled") return JobStatus::CANCELLED;
    return JobStatus::ACTIVE;
}