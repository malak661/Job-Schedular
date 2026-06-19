#pragma once
#include <string>
#include <vector>
#include "models/Job.h"

// ─────────────────────────────────────────────────────────────────────────────
// PersistenceManager
// Saves and loads all jobs to/from a JSON file using nlohmann/json.
// On startup call loadJobs(); on every change call saveJobs().
// ─────────────────────────────────────────────────────────────────────────────
class PersistenceManager {
public:
    explicit PersistenceManager(const std::string& filePath = "jobs.json");

    // Write the job list to disk (overwrites the file)
    void saveJobs(const std::vector<Job>& jobs);

    // Read the job list from disk; returns empty vector if file missing
    std::vector<Job> loadJobs();

private:
    std::string filePath_;
};