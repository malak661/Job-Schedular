#pragma once
#include <string>

enum class ScheduleType {
    ONE_TIME,   // Run once at a specific time
    INTERVAL,   // Run every N seconds
    CRON        // Run based on a cron expression
};

inline std::string scheduleTypeToString(ScheduleType type) {
    switch (type) {
        case ScheduleType::ONE_TIME:  return "one_time";
        case ScheduleType::INTERVAL:  return "interval";
        case ScheduleType::CRON:      return "cron";
        default:                      return "unknown";
    }
}

inline ScheduleType scheduleTypeFromString(const std::string& s) {
    if (s == "one_time")  return ScheduleType::ONE_TIME;
    if (s == "interval")  return ScheduleType::INTERVAL;
    if (s == "cron")      return ScheduleType::CRON;
    return ScheduleType::ONE_TIME;
}