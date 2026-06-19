#include "utils/Validation.h"
#include "models/ScheduleType.h"

bool Validation::validateJobPayload(const nlohmann::json& payload, std::string& outError) {
    if (!payload.contains("name") || !payload["name"].is_string() || payload["name"].get<std::string>().empty()) {
        outError = "Field 'name' is required and must be a non-empty string.";
        return false;
    }
    
    if (!payload.contains("scheduleType") || !payload["scheduleType"].is_string()) {
        outError = "Field 'scheduleType' is required and must be: 'one_time', 'interval', or 'cron'.";
        return false;
    }

    std::string sType = payload["scheduleType"].get<std::string>();
    if (sType != "one_time" && sType != "interval" && sType != "cron") {
        outError = "Invalid 'scheduleType'. Allowed values: one_time, interval, cron.";
        return false;
    }

    if (!payload.contains("command") || !payload["command"].is_string() || payload["command"].get<std::string>().empty()) {
        outError = "Field 'command' is required and must be a non-empty string.";
        return false;
    }

    // Conditional schema evaluations matching Day 2 goals
    if (sType == "interval") {
        if (!payload.contains("intervalSeconds") || !payload["intervalSeconds"].is_number_integer()) {
            outError = "Interval scheduling requires an integer field 'intervalSeconds'.";
            return false;
        }
        if (payload["intervalSeconds"].get<int>() <= 0) {
            outError = "'intervalSeconds' must be greater than 0.";
            return false;
        }
    } else if (sType == "cron") {
        if (!payload.contains("cronExpression") || !payload["cronExpression"].is_string()) {
            outError = "Cron scheduling requires a string field 'cronExpression'.";
            return false;
        }
    }

    // Optional structure verification for retry policies
    if (payload.contains("retryPolicy")) {
        auto policy = payload["retryPolicy"];
        if (!policy.contains("maxRetries") || !policy["maxRetries"].is_number_integer() ||
            !policy.contains("retryDelaySec") || !policy["retryDelaySec"].is_number_integer()) {
            outError = "'retryPolicy' object must contain integer 'maxRetries' and 'retryDelaySec' fields.";
            return false;
        }
    }

    return true;
}