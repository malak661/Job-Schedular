#pragma once
#include <string>
#include <chrono>
#include <stdexcept>

using TimePoint = std::chrono::system_clock::time_point;

// ─────────────────────────────────────────────────────────────────────────────
// Minimal Cron Parser
// Supports only the subset needed for this project:
//
//   *  *  *  *  *
//   │  │  │  │  └── day of week (0-6, Sun=0)  — ignored for MVP
//   │  │  │  └───── month       (1-12)         — ignored for MVP
//   │  │  └───────── day        (1-31)
//   │  └──────────── hour       (0-23)
//   └─────────────── minute     (0-59)
//
// Supported patterns:
//   *  * * * *       → every minute
//   */5 * * * *      → every 5 minutes
//   0  * * * *       → top of every hour
//   0  9 * * *       → every day at 09:00
// ─────────────────────────────────────────────────────────────────────────────

struct CronField {
    bool     isStar    = false;  // *
    bool     isStep    = false;  // */N
    int      stepValue = 1;      // N in */N
    int      exactValue = -1;    // exact number, e.g. 0 or 9
};

class CronParser {
public:
    // Validate a cron expression; throws std::invalid_argument if bad
    static void validate(const std::string& expr);

    // Given a cron expression and a reference time (usually "now"),
    // return the next TimePoint when the cron fires.
    static TimePoint nextRun(const std::string& expr,
                             TimePoint           from = std::chrono::system_clock::now());

private:
    static CronField  parseField(const std::string& token, int min, int max);
    static bool       fieldMatches(const CronField& f, int value);
};