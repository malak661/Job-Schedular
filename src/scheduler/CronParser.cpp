#include "scheduler/CronParser.h"
#include <sstream>
#include <vector>
#include <ctime>
#include <stdexcept>
#include <iostream>

// ── Internal helpers ──────────────────────────────────────────────────────────

static std::vector<std::string> splitTokens(const std::string& expr) {
    std::istringstream iss(expr);
    std::vector<std::string> tokens;
    std::string tok;
    while (iss >> tok) tokens.push_back(tok);
    return tokens;
}

CronField CronParser::parseField(const std::string& token, int min, int max) {
    CronField f;

    if (token == "*") {
        f.isStar = true;
        return f;
    }

    // */N  — step
    if (token.size() > 2 && token[0] == '*' && token[1] == '/') {
        f.isStep = true;
        f.stepValue = std::stoi(token.substr(2));
        if (f.stepValue <= 0)
            throw std::invalid_argument("Step value must be > 0: " + token);
        return f;
    }

    // Plain number
    int val = std::stoi(token);
    if (val < min || val > max)
        throw std::invalid_argument("Field value " + token +
                                    " out of range [" + std::to_string(min) +
                                    "," + std::to_string(max) + "]");
    f.exactValue = val;
    return f;
}

bool CronParser::fieldMatches(const CronField& f, int value) {
    if (f.isStar)    return true;
    if (f.isStep)    return (value % f.stepValue) == 0;
    return f.exactValue == value;
}

// ── Public API ────────────────────────────────────────────────────────────────

void CronParser::validate(const std::string& expr) {
    auto tokens = splitTokens(expr);
    if (tokens.size() != 5)
        throw std::invalid_argument(
            "Cron expression must have exactly 5 fields: \"" + expr + "\"");

    // Parse each field to validate ranges (throws on error)
    parseField(tokens[0], 0, 59);   // minute
    parseField(tokens[1], 0, 23);   // hour
    parseField(tokens[2], 1, 31);   // day
    parseField(tokens[3], 1, 12);   // month  (ignored in matching for MVP)
    parseField(tokens[4], 0,  6);   // weekday(ignored in matching for MVP)
}

TimePoint CronParser::nextRun(const std::string& expr, TimePoint from) {
    auto tokens = splitTokens(expr);
    if (tokens.size() != 5)
        throw std::invalid_argument("Invalid cron expression: " + expr);

    CronField minuteField  = parseField(tokens[0], 0, 59);
    CronField hourField    = parseField(tokens[1], 0, 23);
    // day / month / weekday not used in MVP matching

    // Convert 'from' to broken-down local time, advance by 1 minute, then
    // scan forward minute-by-minute until minute & hour both match.
    // Cap the search at 1 year (525600 minutes) to avoid infinite loops.

    std::time_t t = std::chrono::system_clock::to_time_t(from);
    t += 60;  // always move at least 1 minute into the future

    std::tm* tm_ptr = std::localtime(&t);
    tm_ptr->tm_sec = 0;  // always fire at second 0

    for (int i = 0; i < 525600; ++i) {
        if (fieldMatches(minuteField, tm_ptr->tm_min) &&
            fieldMatches(hourField,   tm_ptr->tm_hour)) {
            // Found a matching slot
            std::time_t next = std::mktime(tm_ptr);
            return std::chrono::system_clock::from_time_t(next);
        }
        // Advance by 1 minute
        t += 60;
        tm_ptr = std::localtime(&t);
        tm_ptr->tm_sec = 0;
    }

    throw std::runtime_error("Could not find next run time for cron: " + expr);
}