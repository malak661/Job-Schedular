#include "persistence/PersistenceManager.h"
#include "third_party/json.hpp"
#include <fstream>
#include <iostream>
#include <ctime>

using json = nlohmann::json;

// ── Helpers: TimePoint <-> Unix timestamp (int64) ─────────────────────────────

static int64_t toUnix(const TimePoint& tp) {
    return std::chrono::duration_cast<std::chrono::seconds>(
               tp.time_since_epoch()).count();
}

static TimePoint fromUnix(int64_t t) {
    return TimePoint(std::chrono::seconds(t));
}

// ── Job serialization ─────────────────────────────────────────────────────────

static json jobToJson(const Job& j) {
    return json{
        {"id",              j.id},
        {"name",            j.name},
        {"scheduleType",    scheduleTypeToString(j.scheduleType)},
        {"nextRunTime",     toUnix(j.nextRunTime)},
        {"intervalSeconds", j.intervalSeconds},
        {"cronExpression",  j.cronExpression},
        {"command",         j.command},
        {"status",          jobStatusToString(j.status)},
        {"retryCount",      j.retryCount},
        {"retryPolicy", {
            {"maxRetries",    j.retryPolicy.maxRetries},
            {"retryDelaySec", j.retryPolicy.retryDelaySec}
        }},
        {"createdAt",       toUnix(j.createdAt)},
        {"lastRunAt",       toUnix(j.lastRunAt)}
    };
}

static Job jobFromJson(const json& obj) {
    Job j;
    j.id              = obj.at("id").get<std::string>();
    j.name            = obj.at("name").get<std::string>();
    j.scheduleType    = scheduleTypeFromString(obj.at("scheduleType").get<std::string>());
    j.nextRunTime     = fromUnix(obj.at("nextRunTime").get<int64_t>());
    j.intervalSeconds = obj.value("intervalSeconds", 0);
    j.cronExpression  = obj.value("cronExpression", "");
    j.command         = obj.at("command").get<std::string>();
    j.status          = jobStatusFromString(obj.at("status").get<std::string>());
    j.retryCount      = obj.value("retryCount", 0);

    if (obj.contains("retryPolicy")) {
        j.retryPolicy.maxRetries    = obj["retryPolicy"].value("maxRetries", 0);
        j.retryPolicy.retryDelaySec = obj["retryPolicy"].value("retryDelaySec", 5);
    }

    j.createdAt = fromUnix(obj.value("createdAt", (int64_t)0));
    j.lastRunAt = fromUnix(obj.value("lastRunAt", (int64_t)0));
    return j;
}

// ── Public API ────────────────────────────────────────────────────────────────

PersistenceManager::PersistenceManager(const std::string& filePath)
    : filePath_(filePath) {}

void PersistenceManager::saveJobs(const std::vector<Job>& jobs) {
    json arr = json::array();
    for (const auto& j : jobs) {
        arr.push_back(jobToJson(j));
    }

    std::ofstream ofs(filePath_);
    if (!ofs.is_open()) {
        std::cerr << "[Persistence] Cannot open file for writing: " << filePath_ << "\n";
        return;
    }
    ofs << arr.dump(4);   // pretty-print with 4-space indent
    std::cout << "[Persistence] Saved " << jobs.size()
              << " job(s) to " << filePath_ << "\n";
}

std::vector<Job> PersistenceManager::loadJobs() {
    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) {
        std::cout << "[Persistence] No existing file found at " << filePath_
                  << " — starting fresh.\n";
        return {};
    }

    std::vector<Job> jobs;
    try {
        json arr;
        ifs >> arr;
        for (const auto& obj : arr) {
            jobs.push_back(jobFromJson(obj));
        }
        std::cout << "[Persistence] Loaded " << jobs.size()
                  << " job(s) from " << filePath_ << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Persistence] Parse error: " << e.what() << "\n";
    }
    return jobs;
}